# Night notes — GPU bring-up (2026-12-10)

State survives session restarts. Update after every experiment.

## Layers

| # | Layer | Gate | Status |
|---|-------|------|--------|
| 1 | Device | `marks` contains `6802` | PASS — requires `gpu-io-coherent=1` in kernel args |
| 2 | Submission | `ib-submit` > 0 and IB1 length non-zero | FAIL — client submits 8 dwords, fence-only |
| 3 | Completion | `fence` grows, `completeSwap` called | BLOCKED by layer 2 |
| 4 | Display | screenshot leaves UEFI/boot logo | BLOCKED by layers 2-3 |

## Evidence chain (measured, not inferred)

- `gpu-io-coherent=1` gates `OwnedCoherent` advertisement: `fft-adreno650/NativeAdrenoUserClient.cpp:22,159`. Without it the device floor fails (`BelowFloor { missing: HOST_VISIBLE|HOST_COHERENT|HOST_CACHED }`).
- Turnip dylibs `ac02db9c` and `f8827efa` are identical at `tu_GetPhysicalDeviceMemoryProperties`; the flag lives in the kernel driver, not in Turnip.
- Device path in plugin: `NativeMetalBridgePhase.h:94/120-121`, started from `NativeAdrenoMetalPlugin.mm:777-781`.
- Scanout handoff: `NativeGOPPresenter.cpp:150-168` (`gpuClient` set in `waitSwap`), `expireSwap()` identical to gts.
- Present path for `format=1` (BGRX8888): compute path (`opaque_`), pipeline OK, 1 dispatch recorded, `commit` called, then `waitUntilCompleted` never returns.
- Kernel sees only a fence-only submission: 8 dwords `70bf8003 2ce9c000 00000000 000000ad | 70bf8003 2cea0000 00000000 000000f1` → `num_ibs=0`, `ib1 …+0`, `HANG st00800005`, `fence 0/1`.
- No `vkCmdDispatch` in `drivers/AdrenoMetal/bridge`; the recorder is the translator crate `metal2vulkan`.

## Open question

Does the Metal dispatch reach Vulkan? Next instrumentation targets:

- `metal2vulkan/crates/metal2vulkan/src/record.rs:43,165`
- `.../encoder.rs:2005`
- `.../submit.rs:2728`

Counters wanted: `dispatch`, `end_cb`, `submit`, plus `commandBufferCount` per submit, printed as `ELISH CB: …`.

Reading rules:
- `dispatch>0`, `cbs=0` → recorded into a buffer that is never submitted.
- `dispatch=0` → dropped by the translation layer; read `encoder.rs:2005` conditions.
- `dispatch>0`, `cbs>0`, IB still 0 → submission path in the kernel bridge.

## Rules in force

- One variable per boot; no re-running excluded experiments.
- Source-only proofs; no old images.
- Commit before switching tasks; `scripts/check-invariants.sh` before push.
- Device work must not need a human; QQ only when it does.
