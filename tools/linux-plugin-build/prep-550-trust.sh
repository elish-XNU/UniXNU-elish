#!/bin/sh
# Assemble the device-side GP-550 payload pieces on Linux, after
# build-plugin-linux.sh has produced the bundle:
#   - adrenoprobed (probe daemon) built with the same stubs and signed with ldid,
#   - trust.json with the plugin, daemon and Turnip CDHashes,
#   - owner trust bundle (own module + both original Apple modules),
#   - GPU addon (NGPUADD2) with the new bundle and daemon.
#
# Requires an existing full run of build-plugin-linux.sh (bundle present).
set -eu
HERE=$(cd "$(dirname "$0")" && pwd)
ROOT=$(cd "$HERE/../.." && pwd)
SRC=${ELISH_UNIXNU:-$ROOT/UniXNU}
STUBS=$HERE/stubs-fw
SDK=${ELISH_IOS_SDK:?}
LLVM=${ELISH_LLVM:?}
CLANG=${ELISH_CLANG:-$LLVM/llvm/bin/clang-24}
LIDID=${LIDID:?}
VULKAN_INCLUDE=${VULKAN_HEADERS:-$SRC/.cache/mesa-work/include}
BASE_ADDON=${BASE_ADDON:?set BASE_ADDON to an existing NGPUADD2 addon (the last .cache/inputs/addon/base-fw.bin)}
ORIGINAL_TRUST=${ORIGINAL_TRUST:-$SRC/out/elish/build/original-static-system-trust/original-static-system.bundle}
OUT=$SRC/build/adreno-metal-plugin
BUNDLE=$OUT/NativeAdrenoMetal.bundle
TARGET=arm64-apple-ios17.0

[ -f "$BUNDLE/NativeAdrenoMetal" ] || { echo "run build-plugin-linux.sh first" >&2; exit 1; }
[ -f "$ORIGINAL_TRUST" ] || { echo "ORIGINAL_TRUST must point at original-static-system.bundle" >&2; exit 1; }
[ "$(sha256sum "$ORIGINAL_TRUST" | cut -d' ' -f1)" = 7416ca4f8377146626bb284e2133c76bee6cb4e3ee0af5d648b186235a7323a7 ] || \
  { echo "ORIGINAL_TRUST is not the pinned 21H461 static/System module" >&2; exit 1; }

# 1. Daemon, signed with its launchd entitlements.
cat > "$OUT/adrenoprobed-entitlements.plist" <<'EOF'
<?xml version="1.0" encoding="UTF-8"?>
<!DOCTYPE plist PUBLIC "-//Apple//DTD PLIST 1.0//EN" "http://www.apple.com/DTDs/PropertyList-1.0.dtd">
<plist version="1.0"><dict>
<key>com.apple.private.security.no-container</key><true/>
<key>com.apple.security.iokit-user-client-class</key><array><string>AGXDeviceUserClient</string></array>
<key>com.apple.private.logging.admin</key><true/>
<key>com.apple.private.logging.diagnostic</key><true/>
<key>com.apple.private.logging.stream</key><true/>
</dict></plist>
EOF
"$CLANG" --target=$TARGET -isysroot "$SDK" -O2 -g -fstack-protector-strong -std=c++17 -fuse-ld=lld \
  -I "$STUBS" -I "$SRC/drivers/Adreno740" -I "$SRC/kits/AdrenoPM4" \
  -I "$VULKAN_INCLUDE" -I "$SRC/build/turnip-smoke" \
  "$SRC/drivers/AdrenoMetal/NativeAdrenoProbeDaemon.cpp" -x objective-c++ -fobjc-arc \
  "$SRC/drivers/AdrenoMetal/NativeOsLogExport.mm" -x none "$OUT/AdrenoPM4.o" \
  -framework Foundation -lc++ -lz -o "$OUT/adrenoprobed"
"$LIDID" -S"$OUT/adrenoprobed-entitlements.plist" "$OUT/adrenoprobed"

# 2. trust.json (the shape make-owner-trust-bundle.py reads).
cdhash() { "$LIDID" -h "$1" | sed -n 's/^CDHash=//p'; }
PLUGIN_CDHASH=$(cdhash "$BUNDLE/NativeAdrenoMetal")
DAEMON_CDHASH=$(cdhash "$OUT/adrenoprobed")
TURNIP_CDHASH=$(cdhash "$BUNDLE/libvulkan_freedreno.dylib")
python3 - "$OUT/trust.json" "$PLUGIN_CDHASH" "$DAEMON_CDHASH" "$TURNIP_CDHASH" "$BUNDLE" <<'EOF'
import json, sys, os
out, plugin, daemon, turnip, bundle = sys.argv[1:6]
open(out, 'w').write(json.dumps(dict(cdhash=plugin, daemon_cdhash=daemon, turnip_cdhash=turnip,
    bundle=os.path.basename(bundle), executable_bytes=os.path.getsize(bundle + '/NativeAdrenoMetal'),
    purpose='owner-built plugin and probe daemon; trusted only through an extra owner trust module'), indent=2) + '\n')
EOF

# 3. Owner trust bundle: one owner module (the three hashes) + both original
#    Apple modules, byte for byte. Pure Python; the original bundle is pinned by SHA.
mkdir -p "$SRC/build/original-static-system-trust"
cp "$ORIGINAL_TRUST" "$SRC/build/original-static-system-trust/original-static-system.bundle"
cd "$SRC" && python3 scripts/make-owner-trust-bundle.py

# 4. GPU addon with the new bundle and daemon (NGPUADD2, pure Python).
mkdir -p "$OUT/addon-bin"
cp "$OUT/adrenoprobed" "$OUT/addon-bin/adrenoprobed"
python3 "$SRC/scripts/addon-add-dir.py" "$BASE_ADDON" "$OUT/gpu-addon-550.bin" \
  addons/NativeAdrenoMetal.bundle "$BUNDLE" bin "$OUT/addon-bin"

echo
echo "plugin  cdhash $PLUGIN_CDHASH"
echo "daemon  cdhash $DAEMON_CDHASH"
echo "turnip  cdhash $TURNIP_CDHASH"
sha256sum "$OUT/gpu-addon-550.bin" "$OUT/owner-trust.bundle"
