#!/bin/sh
# Rebuild NativeAdrenoMetal.bundle (arm64, iOS 17) on Linux from this repository,
# without a Mac and without any Apple framework binary:
#
#   - the Rust bridge (metal2vulkan) is cross-compiled for aarch64-apple-ios by rustc,
#   - the ObjC++ plugin is compiled against the hand-written declarations in
#     tools/linux-plugin-build/stubs-fw (Foundation, Metal, IOSurface, QuartzCore,
#     CoreFoundation, IOKit, CommonCrypto, CoreGraphics).  No Apple framework header is
#     read; Apple's usr/include + usr/include/c++/v1 only supply the C/C++ standard
#     library and syscall declarations, whose ABI must match the device (see README),
#   - the bundle is signed with Procursus ldid (SHA-256, 4 KiB pages).
#
# Usage:
#   ./build-plugin-linux.sh            # Rust bridge + plugin + bundle + signature
#   NO_BRIDGE=1 ./build-plugin-linux.sh  # only the plugin; needs BRIDGE_A to exist
#
# External inputs (see README; nothing here is vendored):
#   ELISH_IOS_SDK     iPhoneOS SDK used for headers/tbd only (required)
#   ELISH_LLVM        LLVM toolchain root containing llvm/bin/clang-24 (required)
#   TURNIP_DYLIB      Mac-built libvulkan_freedreno.dylib (required)
#   LIDID             Procursus ldid binary (required)
#   VULKAN_HEADERS    dir containing vulkan/vulkan_core.h (default .cache/mesa-work/include)
#   METAL2VULKAN      pinned metal2vulkan checkout (default .cache/gpu-reference/metal2vulkan)
#   BRIDGE_A          prebuilt libadreno_metal_bridge.a (default build/adreno-metal-bridge/ios/...)
#   ELISH_UNIXNU      UniXNU subtree with the plugin sources (default <repo>/UniXNU)
#   TURNIP_SHADERS    dir with a pre-generated NativeTurnipShaders.h (optional)
set -eu

HERE=$(cd "$(dirname "$0")" && pwd)
ROOT=$(cd "$HERE/../.." && pwd)
SRC=${ELISH_UNIXNU:-$ROOT/UniXNU}
STUBS=$HERE/stubs-fw
SDK=${ELISH_IOS_SDK:-}
LLVM=${ELISH_LLVM:-}
CLANG=${ELISH_CLANG:-${LLVM:+$LLVM/llvm/bin/clang-24}}
LIDID=${LIDID:-}
TURNIP=${TURNIP_DYLIB:-}
VULKAN_INCLUDE=${VULKAN_HEADERS:-$SRC/.cache/mesa-work/include}
METAL2VULKAN=${METAL2VULKAN:-$SRC/.cache/gpu-reference/metal2vulkan}
BRIDGE=${BRIDGE_A:-$SRC/build/adreno-metal-bridge/ios/libadreno_metal_bridge.a}
SHADERS=${TURNIP_SHADERS:-$SRC/build/turnip-smoke}
OUT=$SRC/build/adreno-metal-plugin
BUNDLE=$OUT/NativeAdrenoMetal.bundle
TARGET=arm64-apple-ios17.0

die() { echo "error: $*" >&2; exit 1; }

[ -d "$SRC/drivers/AdrenoMetal" ] || die "no plugin sources in $SRC (git submodule update --init --recursive)"
[ -f "$SRC/drivers/GopFramebuffer/NativeGOPWire.h" ] && [ -f "$SRC/drivers/Adreno740/NativeAdrenoABI.h" ] || \
  die "UniXNU driver submodules missing: git -C <repo> submodule update --init --recursive"
[ -d "$STUBS/Metal" ] || die "missing $STUBS"
[ -n "$SDK" ] && [ -d "$SDK/usr/include" ] || die "ELISH_IOS_SDK must point at an iPhoneOS SDK root (contains usr/include)"
[ -n "$CLANG" ] && [ -x "$CLANG" ] || die "ELISH_LLVM/ELISH_CLANG must point at an LLVM toolchain with llvm/bin/clang-24"
[ -n "$LIDID" ] && [ -x "$LIDID" ] || die "LIDID must point at a Procursus ldid binary"
[ -n "$TURNIP" ] && [ -f "$TURNIP" ] || die "TURNIP_DYLIB must point at the Mac-built libvulkan_freedreno.dylib"
[ -d "$VULKAN_INCLUDE/vulkan" ] || die "VULKAN_HEADERS must contain vulkan/vulkan_core.h (default $VULKAN_INCLUDE)"

# 0. Turnip smoke shaders: GLSL -> SPIR-V, needed as a generated header by the plugin.
if [ ! -f "$SHADERS/NativeTurnipShaders.h" ]; then
  command -v glslc >/dev/null && command -v spirv-val >/dev/null || \
    die "NativeTurnipShaders.h missing and glslc/spirv-val not installed"
  ( cd "$SRC" && python3 scripts/gen-turnip-smoke-shaders.py )
fi
[ -f "$SHADERS/NativeTurnipShaders.h" ] || die "missing $SHADERS/NativeTurnipShaders.h"

# 1. Rust bridge (skipped with NO_BRIDGE=1). cc-rs compiles sha2-asm with clang, so it
#    needs CC (target-forced) and SDKROOT; without SDKROOT it probes `xcrun` and fails.
if [ "${NO_BRIDGE:-0}" != 1 ]; then
  [ -d "$METAL2VULKAN/.git" ] || die "METAL2VULKAN must be the pinned metal2vulkan checkout (see README)"
  mkdir -p "$OUT/cc"
  printf '#!/bin/sh\nexec "%s" --target=%s "$@"\n' "$CLANG" "$TARGET" > "$OUT/cc/clang"
  printf '#!/bin/sh\nfor a in "$@"; do [ "$a" = "--show-sdk-path" ] && { echo "%s"; exit 0; }; done\necho "unsupported xcrun $*" >&2\nexit 1\n' "$SDK" > "$OUT/cc/xcrun"
  chmod +x "$OUT/cc/clang" "$OUT/cc/xcrun"
  echo "== bridge (rustc $(rustc --version | cut -d' ' -f2))"
  ( cd "$SRC" && PATH="$OUT/cc:$PATH" CC="$OUT/cc/clang" SDKROOT="$SDK" IPHONEOS_DEPLOYMENT_TARGET=17.0 \
      python3 scripts/build-adreno-metal-bridge.py --target ios --source "$METAL2VULKAN" )
fi
[ -f "$BRIDGE" ] || die "missing $BRIDGE (run without NO_BRIDGE=1 or set BRIDGE_A)"

# 2. Plugin executable. NATIVE_METAL_BUILD_ID is the same source hash the Mac script uses.
BUILD_ID=$(cd "$SRC" && python3 - <<'EOF'
import hashlib, pathlib
r = pathlib.Path('drivers/AdrenoMetal'); h = hashlib.sha256()
for p in sorted(r.rglob('*')):
    if p.is_file() and '.git' not in p.parts and p.relative_to(r).parts[0] != 'tools' and p.suffix in ('.h','.mm','.cpp','.rs','.patch'):
        h.update(str(p.relative_to(r)).encode()); h.update(p.read_bytes())
print(h.hexdigest())
EOF
)
echo "== plugin (build id $BUILD_ID)"
rm -rf "$OUT"; mkdir -p "$BUNDLE"
"$CLANG" --target=$TARGET -isysroot "$SDK" -O2 -g -Wall -Wextra -Wno-unused-but-set-global \
  -fstack-protector-strong -std=c11 -c "$SRC/kits/AdrenoPM4/AdrenoPM4.c" -o "$OUT/AdrenoPM4.o"
"$CLANG" --target=$TARGET -isysroot "$SDK" -O2 -g -Wall -Wextra -Wno-unused-but-set-global \
  -fstack-protector-strong -std=c++17 -fobjc-arc -Wno-deprecated-declarations -bundle -fuse-ld=lld \
  -I "$STUBS" -I "$SRC/drivers/Adreno740" -I "$SRC/kits/AdrenoPM4" -I "$VULKAN_INCLUDE" -I "$SHADERS" \
  -x objective-c++ "$SRC/drivers/AdrenoMetal/NativeAdrenoMetalPlugin.mm" \
                    "$SRC/drivers/AdrenoMetal/NativeBridgeMetalFrontend.mm" -x none \
  "$OUT/AdrenoPM4.o" "$BRIDGE" -Wl,-dead_strip -Wl,-undefined,dynamic_lookup \
  -DNATIVE_METAL_BUILD_ID="\"$BUILD_ID\"" \
  -framework Foundation -framework Metal -framework IOSurface -lc++ -lobjc -lSystem \
  -o "$BUNDLE/NativeAdrenoMetal"

# 3. Bundle contents: Turnip, Info.plist, gpu-build.json.
cp "$TURNIP" "$BUNDLE/libvulkan_freedreno.dylib"
python3 - "$BUNDLE" "$BUILD_ID" <<'EOF'
import json, plistlib, sys
bundle, build_id = sys.argv[1], sys.argv[2]
open(bundle + '/Info.plist', 'wb').write(plistlib.dumps(dict(
    CFBundleIdentifier='org.blu-sharky.NativeAdrenoMetal', CFBundleExecutable='NativeAdrenoMetal',
    CFBundlePackageType='BNDL', CFBundleVersion='1', CFBundleShortVersionString='1',
    NSPrincipalClass='NativeAdrenoMetalDevice', MinimumOSVersion='17.0'), fmt=plistlib.FMT_XML))
open(bundle + '/gpu-build.json', 'w').write(json.dumps(
    dict(metal_source_sha256=build_id, target='ios', built_on='linux-stubs'), indent=2) + '\n')
EOF

# 4. Strip local symbols, sign the bundle (Procursus ldid: 4 KiB pages, SHA-256; nested
#    Turnip is re-signed with the bundle identifier).
llvm-strip -x "$BUNDLE/NativeAdrenoMetal"
rm -rf "$BUNDLE/NativeAdrenoMetal.dSYM"
"$LIDID" -S "$BUNDLE"

# 5. Proof.
echo
echo "bundle: $BUNDLE"
file "$BUNDLE/NativeAdrenoMetal"
sha256sum "$BUNDLE/NativeAdrenoMetal" "$BUNDLE/libvulkan_freedreno.dylib"
echo "entitlements (ldid -e):"
"$LIDID" -e "$BUNDLE/NativeAdrenoMetal" | sed 's/^/  /'
"$LIDID" -h "$BUNDLE/NativeAdrenoMetal" | grep -E 'Identifier|CodeDirectory|CDHash=' | sed 's/^/  /'
