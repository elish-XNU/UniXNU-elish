# Linux plugin build (NativeAdrenoMetal.bundle without a Mac)

Builds the Adreno Metal plugin bundle for arm64/iOS 17 on Linux, so bridge
changes can be validated on the device without a Mac in the loop.

```
tools/linux-plugin-build/
  build-plugin-linux.sh   # Rust bridge -> plugin -> bundle -> ldid signature
  stubs-fw/               # hand-written compile-only framework declarations
```

The plugin executable is linked against hand-written declarations of
Foundation, Metal, IOSurface, QuartzCore, CoreFoundation, IOKit, CommonCrypto
and CoreGraphics.  **No Apple framework header or framework binary is used.**
An iPhoneOS SDK is still required, but only for the C/C++ system layer:
`usr/include`, `usr/include/c++/v1` and `usr/lib/*.tbd`.  That layer cannot be
hand-written: libc headers define runtime struct layouts (`struct stat`,
`dirent`, `sysctl`) and libc++ must match the ABI of the device's
`/usr/lib/libc++.1.dylib` — substituting glibc/libstdc++ produces symbols that
do not exist on iOS and the image fails to load.

## External inputs (nothing is vendored)

| Variable | What it must point at | How to get it |
| --- | --- | --- |
| `ELISH_IOS_SDK` | iPhoneOS SDK root, e.g. `.../iPhoneOS17.5.sdk` | Public SDK mirror, e.g. `xybp888/iOS-SDKs` (sparse checkout `iPhoneOS17.5.sdk`). 17.5 matches iPadOS 17 devices; the stubs declare the newer Metal API the sources use, so an older SDK is fine. |
| `ELISH_LLVM` | LLVM toolchain root with `llvm/bin/clang-24` | the UniXNU Linux LLVM build used by the rest of the tree |
| `TURNIP_DYLIB` | Mac-built `libvulkan_freedreno.dylib` | `scripts/build-turnip-darwin.py --target ios` on macOS; reuse the last qualified copy |
| `LIDID` | Procursus `ldid` binary | Procursus ldid 2.1.5+ |
| `VULKAN_HEADERS` | dir containing `vulkan/vulkan_core.h` | Khronos Vulkan-Headers, e.g. `vulkan-sdk-1.4.341.0`; default `<UniXNU>/.cache/mesa-work/include` |
| `METAL2VULKAN` | pinned `metal2vulkan` checkout | commit in `scripts/data/gpu-metal-vulkan-inputs.json` (`87a869f7…`); the bridge script applies the recorded patches itself |
| `BRIDGE_A` | prebuilt `libadreno_metal_bridge.a` | default `build/adreno-metal-bridge/ios/…`, produced by the full run |
| `TURNIP_SHADERS` | dir with generated `NativeTurnipShaders.h` | optional; default `build/turnip-smoke`, generated via `glslc`/`spirv-val` |

Checkout: the plugin sources live in the `UniXNU` submodule and its own
`drivers/*`, `kits/*` submodules.  In a fresh clone run
`git submodule update --init --recursive` (the script stops with a hint if
`drivers/GopFramebuffer` or `drivers/Adreno740` is missing).

Host tools: `rustup` with toolchain `1.98.0` and target `aarch64-apple-ios`,
`cargo`, `llvm-as` (LLVM 21+), `glslc`, `spirv-val`, `llvm-strip`, `lld`
(`ld64.lld`).

## Two commands

```sh
# Full: Rust bridge (cross-compiled, ~10 min) + plugin + bundle + ldid signature.
ELISH_IOS_SDK=... ELISH_LLVM=... TURNIP_DYLIB=... LIDID=... ./build-plugin-linux.sh

# Plugin only (~1 min): reuses an existing bridge archive (BRIDGE_A).
NO_BRIDGE=1 ... ./build-plugin-linux.sh
```

Output: `<UniXNU>/build/adreno-metal-plugin/NativeAdrenoMetal.bundle`
(`NativeAdrenoMetal` + `libvulkan_freedreno.dylib` + `Info.plist` +
`gpu-build.json` + `_CodeSignature`).  The script prints `file`,
SHA-256 and the `ldid` CDHash.  **The CDHash (and the byte-identical hash)
change on every link — that is expected**; the owner trust module must be
regenerated for the new bundle.

## The pitfall that costs an afternoon

**Every C declaration in `stubs-fw` must be inside `extern "C"`.**  Without it
the Objective-C++ compiler emits C++-mangled imports (`__Z15IOSurfaceCreatePK14__CFDictionary`
instead of `_IOSurfaceCreate`).  With `-Wl,-undefined,dynamic_lookup` the link
**succeeds anyway**, and the failure only shows up at load time on the device as
`symbol not found`. All eight stub headers wrap their declarations with
`#ifdef __cplusplus extern "C" { … } #endif`; keep it that way when editing.

Other traps:

- cc-rs (for `sha2-asm` inside the Rust bridge) probes `xcrun --show-sdk-path`
  whenever `SDKROOT` is unset.  The script sets `SDKROOT` **and** a `CC` wrapper
  forced to `--target=arm64-apple-ios17.0`; without both, the bridge build stops
  with `xcrun shim: unsupported --show-sdk-path`.
- `llvm-strip`/`ld64.lld` must come from LLVM 23-ish.  The Darwin linker is
  selected with `-fuse-ld=lld` (`-fuse-ld=ld64`/`ld64.lld` are rejected).
- `Procursus ldid` signs a bundle recursively and re-signs the bundled Turnip,
  so the Turnip CDHash also changes; with `ldid -S <bundle>` the CodeDirectory
  has `flags=0x0` (the Mac `codesign` reference has `0x2 adhoc`).  If a trust
  module ever insists on the adhoc bit, that must be re-validated on device.
- The plugin's framework declarations are compile-only: a wrong signature shows
  up at runtime, not at build time.  "Loads and runs" is what this tool proves;
  functional correctness stays with the on-device runs.
