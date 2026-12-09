#!/usr/bin/env bash
# Build and sign the collector and native supplicant with Xcode. Run on macOS.
set -euo pipefail
root=$(cd "$(dirname "$0")/../.." && pwd)
out=${1:?usage: bash tools/wifi-userspace/build-ios.sh NEW_OUTPUT_DIR}
wifi=$(cd "${ELISH_ATH12K_WIFI_DIR:-$root/.cache/ref/Ath12kWifi-28de}" && pwd)
unixnu=${ELISH_UNIXNU:-$root/UniXNU}
pin=28de7b91d7a880682b777e0e3564245a99dbc3f5
target=arm64-apple-ios17.0
sdk=$(xcrun --sdk iphoneos --show-sdk-path)
clang=$(xcrun --sdk iphoneos --find clang)

if [[ $(git -C "$wifi" rev-parse HEAD) != "$pin" ]]; then
    echo "Expected Ath12kWifi revision $pin" >&2
    exit 1
fi
mkdir -- "$out"
out=$(cd "$out" && pwd)
work=$out/ath12k
mkdir -p "$work/out" "$out/bin" "$out/wifi-bin"
git -C "$wifi" archive "$pin" | tar -xf - -C "$work"
ln -s "$wifi/deps" "$work/deps"

# Adapt the gts7xlwifi@4f36190089e0 build_supplicant recipe, including its private output.
python3 - "$work" "$target" <<'PY'
from pathlib import Path
import sys

work = Path(sys.argv[1])
source = (work / 'tools/build-supplicant.py').read_text()
for old, new in (
    ('arm64e-apple-ios27.0', sys.argv[2]),
    ('out/wpa-{args.target}', 'out/wpa-{args.target}17'),
    ('"wpa_supplicant", "V=1"', '"wpa_supplicant", "V=1", "CONFIG_DEBUG_SYSLOG=y"'),
):
    if source.count(old) != 1:
        sys.exit(f'Ath12kWifi build recipe changed at {old!r}')
    source = source.replace(old, new)
(work / 'out/build-supplicant-ios17.py').write_text(source)
PY
PATH="$(dirname "$clang"):$PATH" python3 "$work/out/build-supplicant-ios17.py" --target ios --jobs "${JOBS:-8}"
install -m 0755 "$work/out/wpa-ios17/bin/wpa_supplicant" "$out/wifi-bin/unixnu-wpa_supplicant"
# Remove the debug map, which records paths from the build machine.
xcrun strip -S "$out/wifi-bin/unixnu-wpa_supplicant"

"$clang" --target="$target" -isysroot "$sdk" -O2 -c "$root/package/radio/ElishRootLog.c" -o "$out/ElishRootLog.o"
"$clang" --target="$target" -isysroot "$sdk" -O2 -std=c++17 -fobjc-arc \
    "$unixnu/drivers/AdrenoMetal/NativeOsLogExport.mm" "$out/ElishRootLog.o" \
    -framework Foundation -lc++ -lz -o "$out/bin/adrenoprobed"

python3 - "$out" <<'PY'
from pathlib import Path
import plistlib
import sys

out = Path(sys.argv[1])
wifi = {'com.apple.private.security.no-container': True}
collector = dict(wifi, **{f'com.apple.private.logging.{key}': True for key in ('admin', 'diagnostic', 'stream')})
(out / 'wifi.plist').write_bytes(plistlib.dumps(wifi))
(out / 'collector.plist').write_bytes(plistlib.dumps(collector))
PY
codesign --force --sign - --pagesize 4096 --identifier org.unixnu.wifi.supplicant \
    --entitlements "$out/wifi.plist" "$out/wifi-bin/unixnu-wpa_supplicant"
codesign --force --sign - --pagesize 4096 --identifier adrenoprobed \
    --entitlements "$out/collector.plist" "$out/bin/adrenoprobed"

cd "$out"
for file in bin/adrenoprobed wifi-bin/unixnu-wpa_supplicant; do
    [[ $(xcrun lipo -archs "$file") == arm64 ]]
    build=$(xcrun vtool -show-build "$file")
    grep -Eq '^[[:space:]]+platform IOS$' <<< "$build"
    grep -Eq '^[[:space:]]+minos 17\.0$' <<< "$build"
    codesign --verify --strict "$file"
done
shasum -a 256 bin/adrenoprobed wifi-bin/unixnu-wpa_supplicant > SHA256SUMS
