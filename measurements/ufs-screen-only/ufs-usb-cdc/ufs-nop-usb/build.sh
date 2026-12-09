#!/usr/bin/env bash
set -euo pipefail

out=$(cd -- "$(dirname -- "$0")" && pwd)
device=${ELISH_PROBE_DEVICE:-"$out/device"}
result="$out"
probe=15
reset=${ELISH_ROOT_RESET_SECONDS:-45}
extra_args=()
data_args=()
if [[ ${1:-} == --firmware-list ]]; then
    result="$out/run-firmware-list-usb"
    probe=16
    extra_args=(--kernel-arg native-ufs-probe=16)
    mkdir -- "$result"
elif [[ ${1:-} == --output ]]; then
    result=${2:?expected the output directory}
    if [[ ${3:-} == --root-check ]]; then
        probe=10
        extra_args=(--kernel-arg native-ufs-probe=10 --kernel-arg native-ufs-diagnostics=1 --kernel-arg native-ufs-root-reset=45)
    elif [[ ${3:-} == --root-media ]]; then
        : "${ELISH_ROOT_UFS_ARCHIVE:?expected the ABI-checked, verified-root archive}"
        probe=0
        extra_args=(--kernel-arg native-ufs-probe=0 --kernel-arg native-ufs-root=1 --kernel-arg pmgr=2
                    --kernel-arg native-ufs-diagnostics=1 --kernel-arg native-ufs-root-reset=$reset --kernel-arg offline-apfs-load=1)
    fi
    mkdir -- "$result"
    result=$(realpath -- "$result")
fi
if [[ -n ${ELISH_OWNER_DATA_SEED:-} ]]; then
    data_args=(--data-ramdisk "$ELISH_OWNER_DATA_SEED")
fi
if [[ ${ELISH_PANIC_ON_CRASH_DISABLED:-0} == 1 ]]; then
    extra_args+=(--kernel-arg panic_on_crash_disabled=1)
fi
if [[ ${ELISH_OWNER_LOG:-0} == 1 ]]; then
    extra_args+=(--kernel-arg elish-owner-log=1)
fi
if [[ ${ELISH_DISPLAY_CAPTURE:-0} == 1 ]]; then
    extra_args+=(--kernel-arg offline-screenshot=1)
fi
if [[ -n ${ELISH_UI_TRACE_SOURCE:-} ]]; then
    extra_args+=(--kernel-arg "boot-ui-focus3=${ELISH_UI_TRACE_FOCUS3:-budd}"
                 --kernel-arg "boot-ui-focus4=${ELISH_UI_TRACE_FOCUS4:-chronod}")
    if [[ -n ${ELISH_UI_TRACE_FOCUS:-} ]]; then
        extra_args+=(--kernel-arg "boot-ui-focus=$ELISH_UI_TRACE_FOCUS")
    fi
fi
if [[ ${ELISH_LEGACY_DISPLAY:-0} == 1 ]]; then
    extra_args+=(--kernel-arg offline-mobile-graphics-load=1 --kernel-arg offline-legacy-pm=1
                 --kernel-arg offline-legacy-register=1 --kernel-arg offline-legacy-gop=1
                 --kernel-arg offline-legacy-validate=1 --kernel-arg offline-legacy-phase=4
                 --kernel-arg offline-legacy-transfer=1 --kernel-arg offline-legacy-cpu-present=1
                 --kernel-arg offline-legacy-verdict=1)
fi
if [[ ${ELISH_GPU:-0} == 1 ]]; then
    extra_args+=(--kernel-arg pipa-gpu=12 --kernel-arg fb-gpu=1)
fi
if [[ -n ${ELISH_GENI_I2C_SOURCE:-} ]]; then
    [[ ${ELISH_LEGACY_DISPLAY:-0} == 1 && -f $ELISH_GENI_I2C_SOURCE && -f ${ELISH_GENI_I2C_SOURCE%.c}.h ]] || {
        echo 'Backlight requires ELISH_LEGACY_DISPLAY=1 and the UniXNU-sheng GeniI2c.c/.h pair' >&2
        exit 1
    }
    export ELISH_GENI_I2C_SOURCE=$(realpath -- "$ELISH_GENI_I2C_SOURCE")
    # Off by default: the service's boot-time engine bring-up/worker hangs the kernel within minutes (build-105/106, 101 too);
    # the battery and speaker-amp probes in the same file are unaffected. ELISH_BACKLIGHT=1 re-enables it while that is fixed.
    extra_args+=(--kernel-arg "elish-backlight=${ELISH_BACKLIGHT:-0}")
fi
if [[ -n ${ELISH_DSP_REF:-} ]]; then
    [[ ${ELISH_LEGACY_DISPLAY:-0} == 1 && -d $ELISH_DSP_REF ]] || {
        echo 'DSP survey requires ELISH_LEGACY_DISPLAY=1 and the UniXNU-gts7xlwifi checkout' >&2
        exit 1
    }
    export ELISH_DSP_REF=$(realpath -- "$ELISH_DSP_REF")
    adsp_mode=${ELISH_ADSP_MODE:-1}
    if [[ $adsp_mode != 1 && $adsp_mode != 2 ]]; then
        echo 'ELISH_ADSP_MODE must be 1 (survey) or 2 (start ADSP)' >&2
        exit 2
    fi
    extra_args+=(--kernel-arg "t970-adsp=$adsp_mode" --kernel-arg t970-sensors=1)
fi
if [[ ${ELISH_KEY_STORE:-0} == 1 ]]; then
    [[ ${ELISH_LEGACY_DISPLAY:-0} == 1 ]] || { echo 'ELISH_KEY_STORE requires ELISH_LEGACY_DISPLAY=1' >&2; exit 1; }
    # offline-key-events publishes the AppleKeyStore notification service; aks lets its user
    # client answer the state queries on this board, which has no SEP.
    extra_args+=(--kernel-arg offline-key-events=1 --kernel-arg aks=1)
fi
if [[ -n ${ELISH_TOUCH_STOCK_BOOT:-} ]]; then
    [[ ${ELISH_LEGACY_DISPLAY:-0} == 1 ]] || { echo 'Touch requires ELISH_LEGACY_DISPLAY=1' >&2; exit 1; }
    : "${ELISH_TOUCH_REFS:?set ELISH_TOUCH_REFS to the directory of pinned touch repositories}"
    extra_args+=(--kernel-arg elish-touch=5 --kernel-arg offline-hid-input=1
                 --kernel-arg offline-hid-home=1 --kernel-arg sheng-touch-hid=1)
fi
if [[ -n ${ELISH_RADIO_ARGS:-} ]]; then
    read -r -a radio_args <<< "$ELISH_RADIO_ARGS"
    extra_args+=("${radio_args[@]}")
fi
root=$(dirname -- "$(realpath -- "$out/device/drivers")")
p="$root/measurements/ufs-screen-only"
host="$root/measurements/qemu-baseline/host"
module="$out/.cache/usb-source"
kc="$root/measurements/qemu-baseline/source-trial/ipsw/21H461/kernelcache.decompressed"
u="$root/uefi-elish"
record="$p/out/elish/tree/build/xnu/ios-obj/DEVELOPMENT_ARM64_BCM2837/pexpert/DEVELOPMENT/pe_kprintf.o.json"
export PATH="$host/sysroot/usr/bin:$host/unixnu-linux/llvm/bin:$host/ldid:$PATH"
export LD_LIBRARY_PATH="$host/sysroot/usr/lib${LD_LIBRARY_PATH:+:$LD_LIBRARY_PATH}"
export UNIXNU_TOOLCHAIN="$host/unixnu-linux" PYTHONDONTWRITEBYTECODE=1
# A payload-only rebuild reuses the kernel an earlier full build produced (build-130/132 did
# this); it needs neither the compile records nor the bwrap shim overlay.
if [[ ${ELISH_PAYLOAD_ONLY:-0} != 1 ]]; then
# /tmp is wiped on reboot; the shim directory lives with the build so the sandbox is reproducible.
sandbox=(bwrap --dev-bind / / --overlay-src /usr/bin --overlay-src "$out/.cache/bwrap-shims" --ro-overlay /usr/bin)
# A first build has no compile records. Run the kernel once so the archive builders and
# UsbSmoke get them, then rebuild with the patched configuration below. The bootstrap is
# allowed to stop at the link; only the compile records are required of it.
if [[ ! -f "$record" ]]; then
    ( cd "$root/UniXNU" && ADRENO650_PACKAGE="$p/out/elish/tree/kits/elish" \
        "${sandbox[@]}" -- ./unixnu build kernel -D "$device" --out "$p/out" --kernelcache "$kc" ) || true
    [[ -f "$record" ]] || { echo 'bootstrap build did not produce compile records' >&2; exit 1; }
fi
"${sandbox[@]}" -- python3 "$module/scripts/build.py" --compile-record "$record" --soc soc/Sm8250.h \
    --output "$out/.cache/qud" --replace
"${sandbox[@]}" -- python3 - "$module" "$record" "$out" > "$out/build-smoke.log" 2>&1 <<'PY' || { grep -m 5 'error:' "$out/build-smoke.log"; exit 1; }
import json, os, runpy, subprocess, sys
from pathlib import Path
module, record, out = map(Path, sys.argv[1:])
compile_flags = runpy.run_path(str(module/'scripts/build.py'))['compile_flags']
flags, cwd = compile_flags(json.loads(record.read_text().rstrip().rstrip(',')))
flags += ['-DELISH_OWNER_ROOT_TRACE=' + ('1' if os.environ.get('ELISH_ROOT_POLICY_ARCHIVE') else '0')]
flags += ['-DELISH_OWNER_DATA_TRACE=' + ('1' if os.environ.get('ELISH_OWNER_DATA_SEED') else '0')]
flags += ['-DELISH_LEGACY_DISPLAY_TRACE=' + ('1' if os.environ.get('ELISH_LEGACY_DISPLAY') == '1' else '0')]
flags += ['-DELISH_GPU_TRACE=' + ('1' if os.environ.get('ELISH_GPU') == '1' else '0')]
flags += ['-DELISH_DSP_TRACE=' + ('1' if os.environ.get('ELISH_DSP_REF') else '0')]
trace = os.environ.get('ELISH_UI_TRACE_SOURCE')
if trace:
    trace = Path(trace).resolve(strict=True)
    flags += ['-DELISH_UI_TRACE=1', '-DUMI_RUNTIME_TRACE=1', '-I'+str(trace)]
    task_record = record.parents[2]/'osfmk/DEVELOPMENT/task.o.json'
    task_flags, task_cwd = compile_flags(json.loads(task_record.read_text().rstrip().rstrip(',')))
    for name in ('BootProcessProbe', 'BootUiTraceProbe'):
        subprocess.run(task_flags + ['-DUMI_RUNTIME_TRACE=1', '-c', str(trace/(name+'.c')),
                                     '-o', str(out/(name+'.o'))], cwd=task_cwd, check=True)
subprocess.run(flags + ['-I'+str(module/'include'), '-c', str(out/'UsbSmoke.c'), '-o', str(out/'UsbSmoke.o')], cwd=cwd, check=True)
PY
fi

config="$p/out/elish/.config"
saved_config=$(mktemp "$out/.config.XXXXXX")
cp -p -- "$config" "$saved_config"
trap 'mv -- "$saved_config" "$config"' EXIT
python3 - "$config" "$out" <<'PY'
import os
import sys
from pathlib import Path

config, out = map(Path, sys.argv[1:])
original = 'CONFIG_XNU_EXTRA_LD_ARCHIVES="{tree}/build/link-stubs/libLinkStubs.a"'
contents = config.read_text()
assert contents.count(original) == 1
inputs = f'{out}/UsbSmoke.o -Wl,-force_load,{out}/.cache/qud/libQcomXnuUsbDebug.a'
if os.environ.get('ELISH_UI_TRACE_SOURCE'):
    inputs += f' {out}/BootProcessProbe.o {out}/BootUiTraceProbe.o'
wifi = os.environ.get('ELISH_WIFI_ARCHIVE')
if wifi:
    assert Path(wifi).is_file(), wifi
    inputs += f' -Wl,-force_load,{wifi}'
contents = contents.replace(original, f'{original[:-1]} {inputs}"')
owner = os.environ.get('ELISH_ROOT_POLICY_ARCHIVE')
if owner:
    for name, path in (('VERIFIED_ROOT', owner), ('NATIVE_VIRTIO_BLOCK', os.environ['ELISH_ROOT_VIRTIO_ARCHIVE'])):
        assert Path(path).is_file(), path
        contents += f'\nCONFIG_XNU_{name}_ARCHIVE="{path}"'
    for name in ('NATIVE_VIRTIO_BLOCK', 'VERIFIED_ROOT_PROBE', 'OWNER_ROOT_AUDIT', 'OWNER_ROOT_TRUST',
                 'OWNER_CACHE_MOUNT', 'OWNER_CACHE_STARTUP', 'OWNER_BOOT_MANIFEST', 'OWNER_UNION_SYSTEMOS'):
        contents += f'\nCONFIG_XNU_{name}=y'
    contents += '\nCONFIG_XNU_OWNER_ROOT_VOLUME_UUID="04769D26-2CA0-4825-B443-E2E5F88300F2"\n'
    seed = os.environ.get('ELISH_OWNER_DATA_SEED')
    if seed:
        assert Path(seed).is_file(), seed
        contents += '\nCONFIG_XNU_OWNER_DATA_MOUNT=y\nCONFIG_XNU_NATIVE_RAM_BLOCK=y'
        contents += f'\nCONFIG_XNU_OWNER_DATA_VOLUME_UUID="{os.environ["ELISH_OWNER_DATA_UUID"]}"\n'
    if os.environ.get('ELISH_LEGACY_DISPLAY') == '1':
        contents += '\nCONFIG_XNU_NATIVE_LEGACY_DISPLAY=y\n'
    if os.environ.get('ELISH_GPU') == '1':
        contents += '\nCONFIG_XNU_NATIVE_ADRENO=y\n'
config.write_text(contents)
PY
# The display archive authenticates the original IOMobileGraphicsFamily against the previous
# prelinked kernel; publish that exact candidate under the name the recipe reads.
tree="$p/out/elish/tree"
mkdir -p "$tree/build/xnu-prelink" "$tree/build/display-analysis"
ln -sfn "$p/out/elish/kernel/kernel.macho" "$tree/build/xnu-prelink/native-owner-mobile-graphics-candidate.macho"
ln -sfn "$p/out/elish/kernel/kernel.json" "$tree/build/xnu-prelink/native-owner-mobile-graphics-candidate.json"
if [[ ! -f "$tree/build/display-analysis/mobile-graphics-legacy-abi.json" ]]; then
    printf '%s\n' '{"runtime_metadata_checkpoint_sha256":"3044c2beff552911605994c0dc7aa73182066cbb5aed0b396999ceeb5a96da2b"}' > "$tree/build/display-analysis/mobile-graphics-legacy-abi.json"
fi
if [[ ${ELISH_GPU:-0} == 1 ]]; then
    # The A650 driver is a UniXNU submodule; the environment only overrides a local checkout.
    export ADRENO650_DRIVER=${ELISH_ADRENO650_DRIVER:-$root/UniXNU/drivers/Adreno650}
    export ADRENO650_KITS=${ELISH_ADRENO650_KITS:-$tree/kits}
    export ADRENO650_PACKAGE="$tree/kits/elish"
fi
trust_args=(--trust-cache "$p/trustcache.bin")
addon_args=()
if [[ -n ${ELISH_DSP_FIRMWARE_DIR:-} ]]; then
    : "${ELISH_DSP_REF:?DSP firmware needs ELISH_DSP_REF}"
    : "${ELISH_GPU_ADDON:?DSP firmware needs ELISH_GPU_ADDON}"
    stage="$result/dsp-firmware"
    mkdir -p -- "$stage/adsp" "$stage/slpi"
    install -m 0644 -- "$ELISH_DSP_FIRMWARE_DIR/adsp.mbn" "$stage/adsp/adsp.mbn"
    install -m 0644 -- "$ELISH_DSP_FIRMWARE_DIR/slpi.mbn" "$stage/slpi/slpi.mbn"
    (cd "$stage" && sha256sum -c <<'EOF'
73dbebc3bd63887a0bad1b62c6e93b8d82d9429663c51c5a0344257b04a39696  adsp/adsp.mbn
628818315968d2c96867b9366eddf7453610b5a6ec8b77d6f4f91fc9dec34b5b  slpi/slpi.mbn
EOF
    )
    python3 "$root/UniXNU/scripts/addon-add-dir.py" "$ELISH_GPU_ADDON" "$result/dsp.gpuaddon" firmware "$stage"
    ELISH_GPU_ADDON="$result/dsp.gpuaddon"
fi
if [[ -n ${ELISH_GPU_ADDON:-} ]]; then
    trust_args=(--owner-trust-cache "${ELISH_OWNER_TRUST_BUNDLE:?set ELISH_OWNER_TRUST_BUNDLE}")
    addon_args=(--gpu-addon "$ELISH_GPU_ADDON")
    extra_args+=(--kernel-arg gpu-addon=1 --kernel-arg sheng-gpu-addon=1)
fi
# These extra linker inputs are not prerequisites in the legacy Makefile.
linked="$p/out/elish/tree/build/xnu/ios-obj/DEVELOPMENT_ARM64_BCM2837/mach.development.bcm2837.unstripped.noctf"
if [[ -f "$linked" ]]; then
    mv -- "$linked" "$out/previous.unstripped.noctf"
fi
cd "$root/UniXNU"
if [[ ${ELISH_PAYLOAD_ONLY:-0} != 1 ]]; then
"${sandbox[@]}" -- ./unixnu build kernel -D "$device" --out "$p/out" --kernelcache "$kc" > "$result/build-kernel.log" 2>&1 || { tail -55 "$result/build-kernel.log"; exit 1; }
fi
grep -aFq 'ELISH XNU USB READY' "$p/out/elish/kernel/kernel.macho"
# Reproducible payload: pin the ADT random seed and the FAT volume-label timestamp
# (mformat honours SOURCE_DATE_EPOCH). Both are explicit inputs, overridable from the
# environment; the defaults reproduce the build-132 reference image byte for byte.
export ELISH_ADT_RANDOM_SEED=${ELISH_ADT_RANDOM_SEED:-2063952af3cb66c23502a008d7fd04a27977be1ae8c5e5e7cdecbcee6e810ed15d0b59ef9903f32a1abf9eb2845f83c003cd9167312fa1cde49414b450d17b72}
export SOURCE_DATE_EPOCH=${SOURCE_DATE_EPOCH:-1796657412}
./unixnu build payload -D "$device" --out "$p/out" --uefi "$u" "${trust_args[@]}" --unique-chip-id 00000000000000000000000000000001 "${extra_args[@]}" "${data_args[@]}" "${addon_args[@]}" > "$result/build-payload.log" 2>&1 || { tail -35 "$result/build-payload.log"; exit 1; }
grep -Eq "^== kernel args: .*native-ufs-probe=$probe " "$result/build-payload.log"
mtype -i "$p/out/elish/payload/payload.img" ::/EFI/UniXNU/unixnu.toml | grep -qx 'timeout = 3'
./unixnu bootimg -D "$device" --out "$p/out" --uefi "$u" --fd "$u/Build/elishPkg/DEBUG_CLANGPDB/FV/SILICIUM_UEFI.fd" --dtb "$u/Resources/DTBs/elish-stock0.dtb" -o "$result/boot.img" |& tee "$result/build-boot.log"
python3 - "$result" "$probe" <<'PY'
import hashlib, json, sys
from pathlib import Path
out = Path(sys.argv[1]); image = (out/'boot.img').read_bytes()
assert b'ELISH XNU USB READY' in image and b'qcom-usb-debug=1' in image
assert f'native-ufs-probe={sys.argv[2]} '.encode() in image
if sys.argv[2] == '10':
    assert b'native-ufs-root-reset=45 ' in image and b'XNU UFS ROOT: validated NOP IN' in image
if sys.argv[2] == '0':
    assert b'native-ufs-root=1 ' in image and b'NativeUfsBlock' in image
assert hashlib.sha256(image).hexdigest() == json.loads((out/'boot.json').read_text())['image_sha256']
PY
