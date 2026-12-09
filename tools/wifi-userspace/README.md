# elish Wi-Fi userspace (iPadOS 17.7.11, 21H461)

`artifacts/` contains the two signed arm64/iOS 17 executables and their SHA-256
manifest. `wifi-bin/unixnu-wpa_supplicant` runs the native `sheng` backend on
`en0`; `bin/adrenoprobed` is the owner log collector that hands PID 1 to stock
launchd and starts the supplicant from its worker when enabled. Both go into
the existing addon, and both CDHashes go into an additional owner trust module.
The native Wi-Fi kernel, Data seed and stock launchd cache are reused unchanged.
The staged supplicant CDHash is `cfa783434119ce41559e94ea297ef38dd61b6dd9`;
the collector CDHash is `ec827cfc6c89cb31c24949459c1d01b0d99b3b05`.

## Rebuild on macOS

Requires Xcode with the iPhoneOS SDK (tested with Xcode 26.3 and SDK 26.2),
Python 3, Git and GNU Make. Initialize the pinned UniXNU/AdrenoMetal submodules
for `NativeOsLogExport.mm` (built from AdrenoMetal `70e7cb95ad61`). Use a checkout of
[Ath12kWifi at `28de7b9`](https://github.com/UniXNU/Ath12kWifi/tree/28de7b91d7a880682b777e0e3564245a99dbc3f5)
with its locked source dependencies under `deps/` (`tools/fetch-sources.sh`
in that checkout fetches them). From this repository's root:

```bash
ELISH_ATH12K_WIFI_DIR=/path/to/Ath12kWifi tools/wifi-userspace/build-ios.sh wifi-ios-build
```

The script adapts `build_supplicant()` from
[gts7xlwifi `4f36190089e0`](https://github.com/rui12366B/UniXNU-gts7xlwifi/blob/4f36190089e029c22ccbd0e604392720dd53f435/scripts/build-t970-wifi-service.py#L46-L67)
for `arm64-apple-ios17.0` and enables syslog as in
[sheng `7d35109547bf`](https://github.com/UniXNU/UniXNU-sheng/commit/7d35109547bf5c9c6fc11b70e2b8c5d24cd6d024).
It checks both executables' deployment targets and signatures and writes
`SHA256SUMS`. To use your build, pass its output directory as `ELISH_WIFI_PREBUILT`.

## Package on Linux and temporarily boot

Requires Python 3, `mtools`, GNU coreutils, `ldid` (set `LIDID` if outside the
default local toolchain path), UniXNU's addon/trust helpers, and elish UEFI's
`Resources/Scripts/mkbootimg.py` (override the checkout with `UNIXNU_UEFI`).
Use an existing 21H461 elish v1 FAT boot image with the native Wi-Fi control
endpoint, the owner collector hook, and `elish-wifi=6`. The commands below use
the cached `build-118-wifi-fw` image; substitute a compatible local base as needed.

```bash
base=.cache/elish-cadence.fZS6Mt/build-118-wifi-fw/boot.img
out="$(mktemp -d)/image"
ELISH_WIFI_PREBUILT=tools/wifi-userspace/artifacts ELISH_WIFI_SUPPLICANT=1 \
  tools/linux-plugin-build/prep-wifi-userspace.sh "$base" "$out" &&
  fastboot -s 1da8d60 getvar product 2>&1 | grep -Eq '^product: elish[[:space:]]*$' &&
  fastboot -s 1da8d60 boot "$out/boot.img"
```

On the USB console expect `ELISH ULOG: wpa_supplicant started pid=… interface=en0`,
then `ELISH ULOG: en0 IPv4=…` after joining a network and obtaining a non-link-local
address. The service is off unless opted in. Packaging does not require an SDK
when using the signed artifacts.

The upstream supplicant license is in [LICENSE.wpa_supplicant](LICENSE.wpa_supplicant).
