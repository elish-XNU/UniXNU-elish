#!/usr/bin/env bash
# Build Wi-Fi userspace and repack an existing 21H461 Wi-Fi-capable elish boot image.
set -euo pipefail
root=$(cd "$(dirname "$0")/../.." && pwd)
base=${1:?usage: bash tools/linux-plugin-build/prep-wifi-userspace.sh BASE_ELISH_BOOT_IMG NEW_OUTPUT_DIR}
out=${2:?expected a new output directory}
wifi_enabled=${ELISH_WIFI_SUPPLICANT:-0}
case $wifi_enabled in
    0|1) ;;
    *) echo 'ELISH_WIFI_SUPPLICANT must be 0 or 1' >&2; exit 1 ;;
esac
llvm=${ELISH_LLVM:-$root/measurements/qemu-baseline/host/unixnu-linux}
clang=${ELISH_CLANG:-$llvm/llvm/bin/clang-24}
ldid=${LIDID:-$root/measurements/qemu-baseline/host/ldid/ldid}
unixnu=${ELISH_UNIXNU:-$root/UniXNU}
uefi=${UNIXNU_UEFI:-$root/uefi-elish}
prebuilt=${ELISH_WIFI_PREBUILT:-}

if [[ -z $prebuilt ]]; then
    sdk=$(realpath -e "${ELISH_IOS_SDK:?set ELISH_IOS_SDK to a full iPhoneOS SDK, or set ELISH_WIFI_PREBUILT}")
    wifi=$(realpath -e "${ELISH_ATH12K_WIFI_DIR:-$root/.cache/ref/Ath12kWifi-28de}")
    test -r "$sdk/usr/include/ifaddrs.h" && test -r "$sdk/usr/lib/libSystem.tbd" || {
        echo 'ELISH_IOS_SDK must contain iPhoneOS system headers and link stubs' >&2; exit 1;
    }
fi
test -r "$uefi/Resources/Scripts/mkbootimg.py"
mkdir -- "$out"
out=$(realpath "$out")
mkdir -p "$out/bin" "$out/wifi-bin" "$out/etc/wifi"
target=arm64-apple-ios17.0

# Reuse the reference firmware, native Wi-Fi kernel and Data seed byte for byte.
# shortcut: accepts the elish v1 FAT image layout; use the board payload builder for other layouts.
layout=$(python3 - "$base" <<'PY'
import struct
import sys

with open(sys.argv[1], 'rb') as boot:
    header = boot.read(4096)
    boot.seek(0, 2)
    boot_bytes = boot.tell()
if len(header) != 4096 or header[:8] != b'ANDROID!':
    sys.exit('expected an elish Android boot image')
kernel, addr, ramdisk, ramaddr, second, secondaddr, tags, page, version, osver = struct.unpack_from('<10I', header, 8)
offset = page * (1 + (kernel + page - 1) // page) if page else 0
if (not kernel or not ramdisk or
        (addr, ramaddr, second, secondaddr, tags, page, version, osver) !=
        (0x8000, 0x1000000, 0, 0, 0x1e00000, 4096, 1, 0) or
        any(header[48:576]) or any(header[608:1644]) or offset + ramdisk != boot_bytes):
    sys.exit('expected an elish v1 boot image with an uncompressed FAT ramdisk and no extra boot sections')
print(kernel, ramdisk, offset)
PY
)
read -r kernel_bytes ramdisk_bytes ramdisk_offset <<< "$layout"
dd if="$base" of="$out/boot-kernel" bs=4M iflag=skip_bytes,count_bytes skip=4096 count="$kernel_bytes" status=none
dd if="$base" of="$out/payload.img" bs=4M iflag=skip_bytes,count_bytes skip="$ramdisk_offset" count="$ramdisk_bytes" status=none
fat="$out/payload.img"
config=::/EFI/UniXNU/unixnu.toml
payloads=::/EFI/UniXNU/Payloads
if ! markers=$(mtype -i "$fat" "$payloads/kernel.macho" | LC_ALL=C grep -aFo -e 'org.unixnu.wifi.control' -e 'ELISH ULOG:') ||
    [[ $markers != *org.unixnu.wifi.control* || $markers != *'ELISH ULOG:'* ]]; then
    echo 'base kernel is missing native Wi-Fi control or owner logging' >&2; exit 1;
fi
mcopy -i "$fat" "$payloads/kernel.macho.gpuaddon" "$out/base.addon"
mcopy -i "$fat" "$payloads/kernel.macho.trustcache" "$out/base.trust"
mcopy -i "$fat" "$config" "$out/base.toml"
python3 - "$out" "$wifi_enabled" <<'PY'
from pathlib import Path
import re
import sys

out = Path(sys.argv[1])
config = (out / 'base.toml').read_text()

def set_wifi_flag(match):
    args = match[1].split()
    for arg in ('elish-wifi=6', 'elish-owner-log=1', 'gpu-addon=1'):
        if arg not in args:
            sys.exit(f'base boot is missing {arg}')
    args = [arg for arg in args if not arg.startswith('elish-wifi-svc=')]
    if sys.argv[2] == '1':
        args.insert(0, 'elish-wifi-svc=1')
    line = ' '.join(args)
    if len(line.encode()) > 1000:
        sys.exit('boot arguments exceed the elish payload limit of 1000 bytes')
    return f'args = "{line}"'

config, count = re.subn(r'^args = "([^"\n]*)"$', set_wifi_flag, config, flags=re.M)
if count != 1:
    sys.exit('expected one XNU boot argument line in the base image')
(out / 'unixnu.toml').write_text(config)
PY

if [[ -n $prebuilt ]]; then
    prebuilt=$(realpath -e "$prebuilt")
    install -m 0755 "$prebuilt/bin/adrenoprobed" "$out/bin/adrenoprobed"
    install -m 0755 "$prebuilt/wifi-bin/unixnu-wpa_supplicant" "$out/wifi-bin/unixnu-wpa_supplicant"
    (cd "$out" && sha256sum bin/adrenoprobed wifi-bin/unixnu-wpa_supplicant) | cmp "$prebuilt/SHA256SUMS" -
else
    "$clang" --target="$target" -isysroot "$sdk" -O2 -c "$root/package/radio/ElishRootLog.c" -o "$out/ElishRootLog.o"
    "$clang" --target="$target" -isysroot "$sdk" -O2 -std=c++17 -fuse-ld=lld -fobjc-arc \
        "$unixnu/drivers/AdrenoMetal/NativeOsLogExport.mm" -x none "$out/ElishRootLog.o" \
        -framework Foundation -lc++ -lz -o "$out/bin/adrenoprobed"

    # Use the gts7xlwifi arm64/iOS 17 target and sheng's syslog output with the elish backend pin.
    wpa="$wifi/out/wpa-src/wpa_supplicant"
    printf -v flags '%q ' -target "$target" -isysroot "$sdk"
    printf -v includes '%q ' "-I$wifi/include" "-I$wifi/userspace" "-I$wpa" -Werror=implicit-function-declaration
    (
        # The upstream makefile links to a fixed path even with a private BUILDDIR.
        flock 9
        python3 "$wifi/tools/prepare-supplicant.py"
        make -C "$wpa" -B -j "${JOBS:-8}" wpa_supplicant CONFIG_DEBUG_SYSLOG=y \
            "CC=$clang" "BUILDDIR=$out/wpa-build" "EXTRA_CFLAGS=$flags $includes" "LDFLAGS=$flags -fuse-ld=lld"
        install -m 0755 "$wpa/wpa_supplicant" "$out/wifi-bin/unixnu-wpa_supplicant"
    ) 9< "$wifi"

    cat > "$out/entitlements.plist" <<'EOF'
<?xml version="1.0" encoding="UTF-8"?>
<!DOCTYPE plist PUBLIC "-//Apple//DTD PLIST 1.0//EN" "http://www.apple.com/DTDs/PropertyList-1.0.dtd">
<plist version="1.0"><dict><key>com.apple.private.security.no-container</key><true/></dict></plist>
EOF
    sed 's@</dict>@<key>com.apple.private.logging.admin</key><true/><key>com.apple.private.logging.diagnostic</key><true/><key>com.apple.private.logging.stream</key><true/></dict>@' \
        "$out/entitlements.plist" > "$out/collector-entitlements.plist"
    "$ldid" -Hsha256 -S"$out/collector-entitlements.plist" "$out/bin/adrenoprobed"
    "$ldid" -Hsha256 -Iorg.unixnu.wifi.supplicant -S"$out/entitlements.plist" "$out/wifi-bin/unixnu-wpa_supplicant"
fi
printf 'ap_scan=1\n' > "$out/etc/wifi/wpa_supplicant.conf"
collector_hash=$("$ldid" -h "$out/bin/adrenoprobed" | sed -n 's/^CDHash=//p')
wifi_hash=$("$ldid" -h "$out/wifi-bin/unixnu-wpa_supplicant" | sed -n 's/^CDHash=//p')
[[ $collector_hash =~ ^[[:xdigit:]]{40}$ && $wifi_hash =~ ^[[:xdigit:]]{40}$ ]] || {
    echo 'could not read the collector and supplicant CDHashes' >&2; exit 1;
}
python3 "$unixnu/scripts/addon-add-dir.py" "$out/base.addon" "$out/wifi.addon" \
    bin "$out/bin" wifi-bin "$out/wifi-bin" etc/wifi "$out/etc/wifi"
python3 "$unixnu/scripts/trust-append-module.py" "$out/base.trust" "$out/wifi.trust" "$collector_hash" "$wifi_hash"
mcopy -o -i "$fat" "$out/wifi.addon" "$payloads/kernel.macho.gpuaddon"
mcopy -o -i "$fat" "$out/wifi.trust" "$payloads/kernel.macho.trustcache"
mcopy -o -i "$fat" "$out/unixnu.toml" "$config"
python3 "$uefi/Resources/Scripts/mkbootimg.py" --kernel "$out/boot-kernel" --ramdisk "$fat" \
    --header_version 1 --pagesize 4096 --base 0 --kernel_offset 0x8000 --tags_offset 0x1e00000 -o "$out/boot.img"
