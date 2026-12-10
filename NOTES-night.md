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

## 2026-12-10 latest (counter + IB dump done; don't repeat)

- Counter probe landed and booted (`build-cb3`, instrumented Apple-clang bundle): `ELISH CB: dispatch=1 end=4..6 submit=5..7 cbs=9..10`. Dispatch is translated and enters submission; the old "dispatch=0" question is closed.
- Actual client window: `fft-adreno650` single VM, `kDeviceInfo.va_start=0x20000000`, `va_size=0x60000000`, end `0x80000000`; `GpuClientVaStart=0x100000000` is an unused header enum in this path.
- CP stopped on `ib1=0x25e36000+0`, handle 0x13/0x14, 16 KiB mapped BO (slot 0/backboardd), fence 7, outside the last-4 IB log (fences 10/11 at 0x2beea000/0x2cea0000).
- First 64 dwords of 0x25e36000: `70460001 00000031 40bb0801 ...`; PM4: `CP_EVENT_WRITE(0x46) cnt=1` then `type-4 reg=0x801 cnt=187`. No `CP_WAIT_FOR_IDLE/CP_WAIT_MEM_WRITES/CP_WAIT_REG_MEM/CP_SEM_WAIT/CP_DRAW` in the first 64; the hang is after the 187-dword block (`SQE op=0`).
- Ring/doorbell is not the fault: `CP ok ... ring 0 init 0 ... marker a6500c0d` are success codes; live `HANG r?/??` has RPTR=WPTR (e.g. `rbb/bb`).
- Next step: dump the IB at 0x25e36000 from dword 190 onward / around the CP's reached dword, and identify the op=0 packet; do not rebuild the counter probe or the ring prints again.

## 2026-12-10 fix attempt 1 (failed, reverted)

- Kernel PM4 scan clamped to the **submitted** length: fence 11's first type-4 packet declares 190 dwords but the entry says 173, so the scan kept only 2 dwords (`ib-used=2/173`); `HANG st00c01005 ... op=70460004`, `gpu-done=0`. Reverted.
- Next single variable: scan the whole 16 KiB mapping, skip zero padding, use the **last valid packet end** as `used`; this expands short entries (173 → 190) and trims the zero tail (16384 → last packet), then rebuild/boot/120 s.

## 2026-12-10 root cause: fft client window aliases the probe IB/tgt

- fft probe maps its IB at `0x20004000` and target at `0x20005000` (`package/GpuProbe.cpp:1222`). The fft board publishes `kDeviceInfo.va_start=0x20000000` (`package/GpuProbe.cpp:1147`) and `kClientWindows[0]={0x20000000,0x40000000}` (`.cache/ref/fft-adreno650/NativeAdrenoPublish.cpp:117-118`), so the first client BO lands on the probe's IB/tgt. The hung IB at `0x25e36000` contains `CP_EVENT_WRITE` to `0x20004000` (`IB@190` raw), the alias.
- gts `GpuClientVaStart=0x20000000` is safe because its kernel buffers are below 0x20000000; fft's header says `GpuClientVaStart=0x100000000`. Minimal 32-bit-safe fix: start the fft client window at `0x20006000` (or 0x100000000 with a 64-bit table), update `kDeviceInfo.va_start/va_size` and all `kClientWindows` starts.
- The PM4 last-packet clamp/expand fixed entry sizes (`ib-used=190/173`, fence 11 size 760) but the alias keeps fence 7 hung (`HANG op=70460004`, `gpu-done=0`).

## 2026-12-10 window fix 0x20006000 (partial)

- `package/GpuProbe.cpp:1147` kDeviceInfo: `va_start=0x20006000`, `va_size=0x5FFFA000`; `.cache/ref/fft-adreno650/NativeAdrenoPublish.cpp:119` `kClientWindows[0]={0x20006000,0x3FFFA000}`, other slots unchanged.
- Probe IB/tgt 0x20004000/0x20005000 no longer alias the client window. HANG still: `st00800005 rc4/c4 | ib1 25e50000+31 op=0`; the CP now stops inside a client IB with 0x31 dwords remaining; `sub 8/3`, `gpu-done=0`.
- Next: re-apply the last-valid-packet size expand/trim now that the window is clear, and dump 0x25e50000 around the remaining 0x31 dwords; window change alone is not enough.

## 2026-12-10 0x25e50000 dump (window fix retained)

- `0x25e50000` maps a 16 KiB read-only BO (`ELISH IOVA ... 25e50000:h=16 base=25e50000 bytes=16384 perm=1`); last 128 dwords at `0x3F00`/`0x3F40` are all zero. Effective command end is before `0x3F00`; the submitted entry still includes the zero tail.
- Last-4 IB log at 120 s: fences 11/10 sizes 692/964 B (173/241 dword); the hung entry's size is no longer in the 4-slot ring. `ELISH RINGIB rptr=b7 no-ring-packet` (the ring packet before RPTR not parseable).
- HANG persists at `ib1 24e3c000+0 op=0`; `sub 7/2`, `gpu-done=0`.
- Fix belongs in Turnip `tu_knl_darwin.cc` `darwin_submit_add_entries` (clamp `entries[i].size` to the last valid PM4 packet over `entries[i].bo->map`). The image uses a prebuilt `libvulkan_freedreno.dylib`; no Turnip/Mesa rebuild chain is present here, so this fix cannot be built/booted in this environment. Kernel-side clamp is not the requested fix.

## 2026-12-10 Turnip TU ENTRY debug (build-cb-tu1)

- Mac Mesa `85fda3b36405` + local `tu_knl_darwin.cc` `TU ENTRY` os_log (`darwin_submit_add_entries`, valid scan, no clamp). Turnip dylib built on Mac, plugin bundle `6a9ba9d8`, turnip `f57d5d1a`, owner trust `9b288265`; image `build-cb-tu1` SHA-256 `7596c307…`.
- `TU ENTRY` did not reach the USB log: `ELISH ULOG` reports `# no store: OSLogStore missing`, so the os_log export channel is dead. Kernel proxy shows fence 10 `size=16384 ib-used=4096/4096`, fence 9 `size=692`.
- HANG still `ib1 25e3c000+0 op=0`, `sub 6/2`, `gpu-done=0`.
- Next: print each submitted entry's `offset/size/valid` from `NativeAdrenoSubmit` into `ELISH IB`/`ELISH TU` (kernel observation channel; the data is the same Turnip entry), keep the Turnip debug source; or repair OSLogStore export.

## 2026-12-10 forward-valid clamp (build-cb-fwd1)

- Kernel-side forward PM4 scan (type-4 count, type-7 count+1, zero padding skipped) now clamps each entry: `ELISH TU 0: offset=0 size=220 valid=216`; `ELISH IB 0: size=864 ib-valid=216 ib-req=220`. `ib-valid < ib-req` holds.
- HANG still `st00c01005 ... ib1 25e3c000+0 op=0`, `sub 8/2`, `gpu-done=0`. `0x25e3c000` is the end of the `0x24e3c000` 16 MiB mapping, not the clamped entry; the next target is the `CP_INDIRECT_BUFFER`/bad target that points there, not the first-buffer length.

## 2026-12-10 CPIB scan (build-cb-cpib2)

- `ELISH CPIB` empty: no type-7 `CP_INDIRECT_BUFFER(0x3f)` in either submitted buffer. `TU 0 size=173 valid=2` (first CP_EVENT_WRITE, then type-4 count 187 > 173), `TU 1 size=241 valid=237`.
- `0x25e3c000` is not a CPIB base; it is the end of the `0x24e3c000` 16 MiB mapping. The HANG `ib1 25e3c000+0 op=70460004` is a `CP_EVENT_WRITE(0x46)` target, not an indirect buffer.
- First buffer clamped to 8 B (2 dword), second 760 B; `sub 8/2`, `gpu-done=0`.
- Next: scan `CP_MEM_WRITE(0x3d)` and `CP_EVENT_WRITE(0x46)` targets (and the type-4 block continuation), not CPIB.

## 2026-12-10 old Turnip control ac02db9c (build-cb-oldtu)

- Swapped only the Turnip dylib to `ac02db9c` (bundle `959e9662`, trust `6389c055`), kept window fix, `gpu-io-coherent=1`, Apple plugin. Old Turnip loaded (`ELISH GPU DIAG res=e00002e2`, CB line present).
- `ELISH TU 0: size=173 valid=2 firstpkt=2`; `TU 1 size=241 valid=237 firstpkt=2`; `IB 0 size=8`, `IB 1 size=964`. Same `size=173` / type-4 declaration 187 as the new pin: the type-4 packet is split mid-payload (entry 173 dwords, block needs 190).
- HANG unchanged `ib1 25e3c000+0 op=70460004`, `sub 7/2`, `gpu-done=0`. So this is a platform `tu_knl_darwin`/`tu_cs` entry-packaging issue common to both Turnips, not the new Mesa pin.
- Next: fix the CS packaging (reserve the full packet / do not cut a type-4 block across BOs) in the Turnip platform layer; no Mesa-pin bisect needed.

## 2026-12-10 tu_cs slack + EXTERNAL guard (build-cb-tucs)

- `turnip-darwin-submit-cuts.patch` already applied; `turnip-darwin-bo-retire-safe.patch` extracted from gts `6c8b8ffb4e` but `patch --fuzz=3` failed 2/10 hunks on the current Mac tree (needs manual rebase). Recorded, not applied.
- `tu_cs_begin_sub_stream_aligned` now reserves `count*size + 64` (slack) for the sub-stream; `tu_cs_reserve_space` EXTERNAL prints `TU CS OVERFLOW need/have` and returns failure; `tu_cs_end_sub_stream` entry size is the actual `cur-start`. File `tu_cs.cc:331/437/411`.
- New Turnip `cf32a76b`, plugin `4d91df7e`, trust `faca47c6`; image `build-cb-tucs` sha `4a51100e…`.
- Entries: `TU 0 size=4096 valid=382 firstpkt=2`, `TU 1 size=5754 valid=2364 firstpkt=133`, `TU 2 size=241 valid=190 firstpkt=2`; `size >= firstpkt` now holds.
- HANG still `ib1 25e41000+0 op=70460004`, `sub 8/2`, `gpu-done=0`; next scan the CP_EVENT_WRITE target / valid=382, and manually rebase bo-retire-safe.

## 2026-12-10 IBV at the forward-valid end (build-cb-ibv)

- `TU 0 size=220 valid=216`; `IBV off=212`: `0, 0, 70460001 00000031 (CP_EVENT_WRITE), 40bb0801 (type-4 reg 0x801 cnt 187) at 216, 0007fe00 70928000 70268000`, then zeros. The entry ends at 220, so the second 187-dword type-4 block is cut again; the 64-dword slack is not enough for two blocks.
- HANG `ib1 25e41000+0 op=70460004`; `0x25e41000` is the end of the `0x24e41000` 16 MiB mapping (`bytes=16777216`, perm=3), i.e. base+size, outside the BO.
- `turnip-darwin-bo-retire-safe.patch`: still not applied (2/10 hunks fail; needs manual rebase at struct/scope). `submit-cuts` present.
- `sub 8/2`, `gpu-done=0`. Next: size the sub-stream for the actual multi-block state (not a fixed 64 slack), and rebase the two bo-retire hunks.

## 2026-12-10 tu_cs chain not yet implemented (slack removed)

- Fixed 64-dword slack is wrong and has been removed from the Mac `tu_cs.cc` (back to `count*size`); the EXTERNAL `TU CS OVERFLOW need/have` guard stays.
- True chaining needs a multi-entry sub-stream: `tu_cs_end_sub_stream` returns one `tu_cs_entry` and `tu_draw_state` carries one iova/size, so a new block cannot be chained without changing `tu_draw_state`/the draw-state emit path. Not implemented; no build of a chain version.
- Current evidence still `TU 0 size=220 valid=216`, second type-4 at 216 cut; HANG `ib1 25e41000+0 op=70460004`, `sub 8/2`, `gpu-done=0`.
- bo-retire-safe still needs the two manual hunks (struct/scope).

## 2026-12-10 whole-BO reserve (build-cb-whole)

- `tu_cs_begin_sub_stream_aligned` now reserves `MAX2(4096, count*size)` dwords (16 KiB BO) instead of the fixed 64 slack; `tu_cs_end_sub_stream` still records actual `cur-start`. No `TU CS OVERFLOW` in the USB log.
- `TU 0 size=220 valid=190 firstpkt=2`; `IBV` at 186: `CP_EVENT_WRITE`s, `CP_MEM_WRITE` target `0x25e5d0f0` (outside the `25e45000` 64 KiB mapping), then at 216 `40bb0801` type-4 reg 0x801 count 187 with only 3 payload dwords (`0007fe00 70928000 70268000`) before zeros. The block is incomplete in the emitted CS (header says 187, only 3 written), not cut by sub-stream capacity.
- HANG `ib1 25e59000+0 op=70460004`, `sub 8/2`, `gpu-done=0`. Targets at BO end/beyond; next: fix the state builder's type-4 count/payload and the base+size target, not the sub-stream reserve. bo-retire-safe still needs manual rebase.

## 2026-12-10 clean gts Turnip pin+patches (build-cb-gts)

- gts Mesa pin is `85fda3b36405bcaea8bffc64aa4f2651dc90770d` — the same as ours; gts only adds `turnip-darwin-bo-retire-safe.patch` (gts `6c8b8ffb4e`) to the recorded `UniXNU/patches/mesa` set. Built clean: `tu_cs.cc` reverted to HEAD, TU ENTRY debug removed, bo-retire applied (9/10 hunks + one manual `darwin_bo_finish` hunk). Turnip `ac92b3aa`, plugin `1e991188`, trust `cf4a19e1`, image `66dfd0a2…`.
- `TU 0 size=4096 valid=382 firstpkt=2`; `IBV` at 378: `23fa86c0` (type-2/invalid) and `t4 reg=0x502 cnt=2180`; HANG `ib1 25e3c000+0 op=70460004`, `sub 6/2`, `gpu-done=0`.
- The clean gts Turnip reproduces the same HANG, so this is not a Mesa-pin/patch regression; the command stream/state (later type-4 `reg=0x502 cnt=2180` and CP_EVENT_WRITE target) triggers it. Next: inspect the app/state block at that point, not Turnip.

## 2026-12-10 valid=382 word (gts clean evidence)

- `IBV` at 378: `23fa86c0 00000000 00004a00 48840502 | 000a0000 ...`. The first invalid is the type-0 word `000a0000` at offset 382, not a type-4 header; `48840502` at 381 is a payload word (the PM4V parse from 378 is unaligned), so the earlier `t4 reg=0x502 cnt=2180` reading was a misparse.
- CP `op=0` is that type-0 at 382; the entry has bytes to 4096 but the command stream's packet boundary at 382 is followed by type 0. Next: find the app/state builder that emits `000a0000` at that boundary; not Turnip.

## 2026-12-10 copy instrumentation + kernel type-4 IB parse fix (boot-cb-cpy, boot-cb-t4, boot-cb-why, boot-cb-tr)

- `copyFromBuffer:` counters (bridge `noteCopy` + plugin row 46) stayed n=0 over 120 s, and row 46 never appeared: **no buffer→buffer copy of any size** in the GPU client. The `000a0000` is not a copy size; the earlier hypothesis is dead.
- Real defect found in `ibValidDwords` (NativeAdrenoSubmit.cpp): a type-4 header's count was read from bits 29:16 instead of bits 6:0, so `40bb0801` (register 0xbb08, one value) counted as 187 dwords and the scan stopped. `used = valid ? valid : requested` then *clamped the submitted IB to the cut point*, so the CP executed a truncated stream (2 of 173 dwords on one boot).
- Fixed (driver repo commits 5df39c9, a837839, 25f8445): type-4 count = `header & 0x7f` in all three walkers, plus per-entry stop/header and the last four packets in `native_adreno_ib_stop[]`, printed by the probe as `stop=`/`trace=`.
- After the fix: `TU 0 size=241 valid=241 firstpkt=2 trace=235:70460001,237:40bb0801,239:70928000,240:70268000`, `IB 0 size=964 ib-valid=241 ib-req=241`; `IB 1` 241/241 as well. Previously 138/173, 129/220, 2/173.
- HANG moved: no longer `op=70460004` inside a packet; now `st00800005 ... ib1 28da2000+2a0 ib2 0+0 ... HANG sqe pcaa op00000000` — the CP is idle at +0x2a0 of an IB (not one of the logged entries; CPIB targets this boot are 20022380/2aefa000/2af00000, all `bad=0`). fences still incomplete (`accepted=5 retired=4`), `gpu-done=0`.
- Next: identify the IB at 0x28da2000 and why the CP stops at +0x2a0 with op 0 (chain/indirect target or ring), and whether the entry size Turnip reports can exceed the packets it wrote (the 220-dword entry once scanned only to 161).

## 2026-12-10 hang IB identified: an A2D (CP_BLIT) stream (boot-cb-hib, boot-cb-a2d)

- The HANG row's `ib1 <base>+<rem>` is CP_IB1_BASE + CP_IB1_BUFSZ (0x928/0x929/0x92a): `rem` is the **dwords still to fetch**, not an offset.
- The stuck IB is a **2D blit stream**: 16-dword groups of `GRAS_A2D_SRC_XMIN(0x8401)` write + `CP_BLIT` (op 0x2c, 1 payload = 3 = SRC_COPY) + `TPL1_A2D_SRC_TEXTURE_INFO(0xb4c0)` 5 values + `GRAS_A2D_DEST_TL(0x8405)` 2 values. One group per blit, ~96 groups; source base rises per group (0x23ed32c0, 0x23ed3c00, ...), dest is a 1-pixel-wide column (x 258,259,... y 0..599) while the source is 600 wide x 1: a transposed/rotated copy done column by column.
- boot-cb-hib: hang IB total 5754 dwords (owner ring: submit=5, bytes=23016), rem=0x1561 -> the PFP froze after fetching 281 dwords, inside the 18th blit's TPL1_A2D_SRC_TEXTURE_INFO write (base 0x23ed4580); the last complete blit used source 0x23ed3c00.
- boot-cb-a2d: hang IB total 574 dwords (submit=3), rem=0 and RPTR==WPTR (rb7/b7) -> fully fetched; the IB tail is the normal one: `CP_EVENT_WRITE(CACHE_INVALIDATE 0x31)`, `SP_UPDATE_CNTL=0x7fe00`, `CP_WAIT_MEM_WRITES (0x12)`, `CP_WAIT_FOR_IDLE (0x26)`. The CP idles there with SQE op=0.
- So the stream is not cut now: the CP either stalls inside an A2D copy (boot-hib) or finishes the IB and never returns from CP_WAIT_MEM_WRITES (boot-a2d). Either way the ring packet after the IB (which carries the fence) is never reached -> fence and gpu-done stay 0.
- A2D source bases measured in boot-cb-a2d (23e3c000/23e3e000/23e3f000) are all inside one 16 MiB BO (in=1); the source in the boot-hib stop was not resolvable with that image.
- Next: resolve the A2D **destination** buffer address and the first blit group's source/dest at the stop point, and check the 600x1 -> 1x600 transposed blit shape (rotation) the translator/Metal side asks for.

## 2026-12-10 A2D blit parameters: all in bounds, rotate 0 (boot-cb-dst .. boot-cb-bad)

- Stuck IB (574 dwords, submit=3) decoded whole: it is a series of CP_BLIT (op 0x2c, payload 3 = BLIT_OP_SCALE) with `RB_A2D_BLT_CNTL`/`GRAS_A2D_BLT_CNTL`, `RB_A2D_DEST_BUFFER_INFO/BASE/PITCH`, `GRAS_A2D_DEST_TL/BR`, optional `TPL1_A2D_SRC_TEXTURE_INFO`, each followed by `CACHE_INVALIDATE` + `CP_WAIT_MEM_WRITES`.
- Dest bases 21c5d000 / 21c38000 / 21c32000 / 21c2c000 / 21c3e000 / 21c46000 / 21c4a000 are all in one 16 MiB BO at 21c2c000; pitch register 0x40/0x60/0x80/0x100 (x64 = 4096/6144/8192/16384 B) matches the dest rect 0x0fff/0x0bff (4096/3072 px) at 16 bpp. No destination is outside its BO.
- Sources (23e3c000.., 23e45ec0..) are inside one 16 MiB BO; `native_gpu_ib_writes` reports writes=5..21, **bad=0**, incl. 2000a000 (h=a, perm=3) and 25e40010 (h=14, perm=3) — no unmapped write target.
- `a6xx_a2d_blt_cntl.ROTATE` (bits 2:0) is **0** in every blit (03f01780, 03f01700, 04f04a80, 04f04a00, 06f01880): the stream does not ask the hardware to rotate. The 1-row rects (YMIN=YMAX=0, widths 4096/1024) are horizontal strips; BLT_OP_SCALE is used even at 1:1.
- RBBM_STATUS at the stall is 0x00800005: CP_BUSY + AHB busy + GPU_BUSY, but A2D_BUSY/CCU/UCHE all 0 -> the blit engine is idle; the CP spins in SQE firmware (pc 0xcaa) after the IB's final CP_WAIT_MEM_WRITES.
- gts's kernel has no A2D/CP_BLIT code (its only "rotation" mentions are a GPU-reset note); the Turnip dylib is the same Mesa on both boards, so gts is not avoiding A2D.
- Next: bisect the client IB at packet boundaries (cut before the last CP_BLIT at 537, after it at 539, after the events at 571) with a boot-arg size cap, to name the packet the wait is stuck behind; only if the blit is the trigger, switch the frame copy off A2D.

## 2026-12-10 GPU self-test isolated (boot-cb-st)

- The self-test was never skipped: it is on by default (`pipa-gpu-selftest=0` only turns it off); its row (kRowPublish=23) simply was not in the USB line. Now printed as `ELISH GPUP:`.
- Result: `PUBLISH ok submit 0 timer 0 publish 0 | uc 36/36 first 0 at 0 cpumap 0 | rounds 4 4` — both user-client rounds return 4/4 (two BOs, three `CP_MEM_WRITE`, fence wait, CPU read-back). So the CP microcode, ring, framed fence and user-client path all work.
- The self-test contains **no blit/A2D**, so it does not exercise the A2D engine.
- Ring comparison (fft-adreno650 vs gts7xlwifi, generation 7): the framed fence is identical (`CP_SCRATCH(seqno)`, BR thread, CCU invalidate depth/color, BV thread, `CACHE_FLUSH_TS` -> fence+12, BR thread, `CP_WAIT_TIMESTAMP`, `CACHE_FLUSH_TS|IRQ` -> fence+4, both threads, `CP_SET_MARKER`). gts adds `CP_SET_PSEUDO_REG`(0x56), `CP_SET_AMBLE`(0x55), `CP_CONTEXT_SWITCH_YIELD`(0x6b), `CP_SMMU_TABLE_UPDATE` and timeline stamps; fft's ring has none.
- The stuck client stream carries three `CP_SET_AMBLE` packets: addr `2002b000`/112 dwords/type 1 (BIN_PREAMBLE), then addr 0 type 0 (PREAMBLE), addr 0 type 2 (POSTAMBLE). No Mesa source emits CP_SET_AMBLE and fft's ring never sets an amble; the 0x2002b000 address is fixed across boots. Origin still unconfirmed (needs a check on who writes that BO).
- Next: settle who writes 2002b000 (add a peek of that BO's owner at hang time), and port gts's amble/pseudo-reg/yield ring support if the CP is expected to fetch a record nobody provided.

## 2026-12-10 bin-preamble amble is Turnip's own, and not the hang (boot-cb-amb, boot-cb-noamb, boot-cb-perm)

- `0x2002b000` is not residue: it is Turnip's **bin preamble** (`tu_cmd_buffer.cc:2405-2410` `tu_cs_begin_sub_stream` + `tu_emit_bin_preamble`, emitted as `CP_SET_AMBLE(BIN_PREAMBLE)` at `tu_cmd_buffer.cc:2541-2546`). Its content is valid type-4 register writes (`48980401 0000001f 40980501 ...`), a 4096-byte BO (handle c) of `device->sub_cs`, device lifetime, no pool reuse, nothing to clear. The two addr-0/size-0 ambles are the autotune PREAMBLE/POSTAMBLE null branch (`is_perf_cntr_selectable=false`).
- Change: gate the whole CP_SET_AMBLE block on `cmd->device->physical_device->has_preemption` (false on darwin, `tu_knl_darwin.cc:2307`; same field used at `tu_cmd_buffer.cc:1603`). Turnip `988e9b4e`, image build-cb-noamb.
- Result: no `70550003` left in the log (amble gone) and the HANG is unchanged (`st00c20405 ... ib1 2ace2000+15b0`, later `st00800005 ... ib1 25e3c000+0`, sqe pc 0xcaa op 0, fence not advancing, gpu-done=0). The amble is eliminated as a cause.
- A2D dest and source permissions are both 3 (read|write) and in bounds (boot-cb-perm: `dst=21c38000 h=e in=1 perm=3 ... | 23e3c000 h=12 in=1 perm=3`).
- What remains: ring drained (rptr==wptr), IB fully fetched (BUFSZ 0), CP_BUSY=1 with every engine idle, SQE spinning, and an SMMU context-bank-0 fault with a garbage FAR `0xe671be63b4a3` (`fsr 400 syn 3001d`), which fits one memory transaction that never completes. Next: attribute that fault (SMMU SID/FSYNR and whether the FAR appears in any descriptor/IB), not the command stream.

## 2026-12-10 the "SMMU fault" is a misread (boot-cb-smmu)

- Full GPU-SMMU dump added (`ELISH SMMU`, global page + cb0 at 0x8000). Global: sCR0=0x00270406, sGFSR=0, GFSYNR0..2=0 -> no stream/SID fault at all. cb0: SCTLR=0x167, TTBR0=0x00020001_6ca51000, TCR=0x80802020, 0x58=0x00000400, FAR 0x60/0x64 = 0xbe63b4a3/0x0000e671, FSYNR0=0x0003005d, FSYNR1=0xfd.
- `0x400` is not in the kit's fault mask (`FSR_FAULT=0xc00001fe`, ArmSmmu4KProgram.c:3), and writing 0xffffffff to cb+0x58 (the same W1C the kit does at ProgramDisabledContext) leaves it 0x400, with FAR/FSYNR byte-identical, at both 30 s and 120 s. So it is a static config/read-only bit and the FAR/FSYNR are stale power-on register contents, not a fault. The earlier `FAULTS cb0 fsr 400 ...` readings were misleading.
- SMMU is ruled out. Back to the CP: ring drained, IB fully fetched, all engines idle, CP_BUSY with SQE at pc 0xcaa, stuck after the IB's final CP_WAIT_MEM_WRITES. Next A/B: split a submission's several buffers into single-buffer submissions (or submit only buffer 0) to test the IB1/IB2 chain path.

## 2026-12-10 A/B on the two submission hypotheses (boot-cb-one3, boot-cb-drop)

- Variant 1 (`elish-ib-one=1`, only buffers[0] of a multi-buffer submission is put in the ring): first build had `word_count = SubmitIbWords` (3, the payload count) which cut the CP_INDIRECT_BUFFER packet itself -> the self test's submit returned `e00002d6` (aborted) and the GPU never came up. Fixed to `1 + SubmitIbWords` (4); then self test ok 36/36.
  With the fix: `sub 9/5` (4 submissions outstanding), `HANG st00800005 0/0/0 rc5/c5`, gpu=1/0, gpu-done=0. Second buffer/IB2 is NOT the cause.
- Variant 2 (`elish-ib-drop-tail=2`, the client's multi-buffer IBs lose their last two dwords: CP_WAIT_MEM_WRITES 0x70928000 and CP_WAIT_FOR_IDLE 0x70268000; the one-buffer self test keeps its tail): `ELISH IB 1 ... ib-valid=4089 ib-req=4091 mode=0/2`, `sub 6/3`, `HANG st00800005 0/0/20000 ra6/a6`, gpu=1/0, gpu-done=0. The tail wait is not the cause either.
- So the CP stops earlier in the stream, before the tail; the next step is bisecting the IB content itself (cut at packet boundaries) rather than the submission shape.

## 2026-12-10 packet-boundary bisect at 25/50/75% (boot-cb-c25, boot-cb-c50, boot-cb-c75)

- `elish-ib-cut-pct=N` cuts every client (multi-buffer) IB at the last packet boundary <= N% of the entry; the one-buffer self test is untouched.
- 25%: entry 229 dwords -> submitted 156 B (39 dwords). `sub 9/5`, HANG `st00800005 ... rd9/d9`, gpu=1/0, retired=4/6, **gpu-done=0**.
- 50%: entry 161 dwords -> submitted 68 B (17 dwords, the next packet crossed 50%). `sub 11/8`, HANG `... rfb/fb`, gpu=3/0, retired=3/5, **gpu-done=2**.
- 75%: entry ~240 dwords -> submitted 720 B (180 dwords). `sub 11/7`, HANG `... rfb/fb`, gpu=3/0, retired=3/5, **gpu-done=2**.
- Non-monotone: a 17-dword prefix (prologue only) completes and yields gpu-done>0, a 39-dword prefix does not, and a 180-dword prefix again completes some frames. A "last packet boundary" is not a safe stopping point for the GPU (an early cut can stop between a CP_SET_DRAW_STATE enable and its use), so the useful signal is only the 17-vs-39 comparison: the packets between those two prefixes are implicated. HANG rows remain in all three runs (outstanding submissions after the truncated ones).

## 2026-12-10 the 17-45 dword prologue is the a650 magic set, not a bad parameter

- Packets 0..45 of the client IB (head identical in every boot): 0 `CP_EVENT_WRITE(CACHE_INVALIDATE 0x31)`, 2 `SP_UPDATE_CNTL=0xfffff`, 4 `CP_WAIT_FOR_IDLE`, 5 `PC_MODE_CNTL=0x1f`, 7 `PC_POWER_CNTL=2`, 9 `VFD_POWER_CNTL=2`, 11 `TPL1_DBG_ECO_CNTL=0x00108000`, 13 `GRAS_DBG_ECO_CNTL=0`, 15 `SP_CHICKEN_BITS=0x1400`, 17 `SP_DBG_ECO_CNTL=0x01000000`, 19 `HLSQ_DBG_ECO_CNTL=0`, 21 `VPC_DBG_ECO_CNTL=0x02000000`, 23 `UCHE_UNKNOWN_0E12=1`, 25 `SP_NC_MODE_CNTL_2=0`, 27 `SP_PERFCTR_SHADER_MASK=0x3f`, 29 `TPL1_UNKNOWN_B605=0x44`, 31 `HLSQ_UNKNOWN_BE00=0x80`, 33 `HLSQ_UNKNOWN_BE01=0`, 35 `SP_GFX_USIZE=0`, 37 `TPL1_PS_ROTATION_CNTL=0`, 39 `HLSQ_SHARED_CONSTS=0`, 41 `SP_UNKNOWN_A9A8=0`, 43 `SP_MODE_CNTL=5`, 45 `VFD_MODE_CNTL=3`.
- Every 17..39 value equals the a650 row's `raw_magic_regs` in `freedreno_devices.py` (PC 0x1f, PC_POWER 2, VFD_POWER 2, TPL1 0x00108000, SP_CHICKEN 0x1400, SP_DBG_ECO 0x01000000, HLSQ 0, VPC 0x02000000, UCHE 0E12 1). Turnip identifies the GPU correctly; the prologue is the intended a650 errata set, so the "17 vs 39" difference is not a wrong value.
- Blank-one-packet A/B was not run: with correct per-chip values it would only remove errata workarounds, and the 17/39 difference is already explained by truncating a stream whose packets set persistent state (a cut at 39 leaves the magic set half applied, and the next truncated submission then stalls). The kernel has no IOVA write API today (only peekWords), so a content patch would need a new VM poke path.
- Next: make the truncation meaningful by stopping the client after the first submission (or cutting only the first N frames), or locate the CP's stop from CP_IB1_BUFSZ against the packet list of the *unmodified* IB.

## 2026-12-10 scanout forced to a plain Metal copy: still hangs (boot-cb-blit2)

- Switch: `NMB_SCANOUT_BLIT=1` (env read by `GpuScanoutPresenter.h` as `blitOnly`; the plugin sets it before the scanout thread — first via `pipa-scanout-blit=1`, which did not take, then unconditionally for the experiment). With it, `opaqueReady` is false and the presenter uses the Metal blit: one `copyFromBuffer` when `frame.stride == scanout_.stride` (`GpuScanoutPresenter.h:98`), otherwise per-row or a linear-texture copy.
- Evidence it took: marks `... 67b8 ... 6741 6742 6741 6744` — the blit path, encoder, commit; no `6745`/`6750`, so `waitUntilCompleted` never returned even for the single contiguous `copyFromBuffer`.
- Result: `gpu-done=0`, `accepted=3 retired=1 gpu=1/0`, HANG `st00800005 0/0/0 rb7/b7 ib1 25e3c000+0`, IB tail (ELISH HIBT off=498): `702c0001 00000003` (CP_BLIT), `488c0101 00000000`, `408c0001 06f01880`, `48840001 06f01880`, `48acc001 0000f0c4`, `488c2c04 0...0`, `48840502 00000bff`, `408c1704 00000018 21c38000 00000000 00000060` (RB_A2D_DEST_BUFFER_INFO/BASE/PITCH), then the standard tail `CP_EVENT_WRITE(CACHE_INVALIDATE)` / `SP_UPDATE_CNTL=0x7fe00` / `CP_WAIT_MEM_WRITES` / `CP_WAIT_FOR_IDLE`.
- Screenshot: `.cache/inputs/evidence/boot-cb-blit2/screen-90.png` and `screen-150.png` (1600x2560, 35857 bytes, identical).
- So the A2D transpose is not the cause: the simplest non-rotated buffer-to-buffer copy goes through the same A2D/CP path and stalls at the same wait.

## 2026-12-10 footer comparison + clock-gating A/B (boot-cb-nohwcg)

- Footer: the ring is already **generation 6** (`GpuProbe.cpp:917` `gRing->setGeneration(6)`), so a submission is CP_SCRATCH(2) + `CP_EVENT_WRITE(CACHE_FLUSH_TS|IRQ)` exactly as Linux a6xx_submit; the framed BV/BR fence is not used. The client IB's tail (`CACHE_INVALIDATE`, `SP_UPDATE_CNTL=0x7fe00`, `CP_WAIT_MEM_WRITES`, `CP_WAIT_FOR_IDLE`) is Turnip's own and matches Mesa on Linux. No missing CACHE_FLUSH / ZPASS_DONE / CP_SCRATCH, order identical. Turnip's A2D state set (RB/GRAS A2D BLT_CNTL, PIXEL_CNTL, DEST info/base/pitch, SP_A2D_OUTPUT_INFO) is the full set Mesa writes; there is no extra global A2D enable.
- A2D IFMT in the stuck blits is 6 = R2D_INT16 with FMT6 0x18, i.e. those blits move a 16-bit integer image (not the BGRA frame); the parameter set is self-consistent.
- Single change tried: `pipa-gpu-hwcg=0` (no GPU clock gating, GpuProbe.cpp setHwcg) because A2D_BUSY=0 while the CP waits. Result `hwcg 0>0`, self test ok, still `HANG st00c51005 ... ib1 25e50000+0 ib2 28d9c000+0`, `accepted=3 retired=1`, gpu-done=0. Clock gating is not the cause.

## 2026-12-10 forced r3d (no A2D): still hangs (boot-cb-r3d)

- Experiment: all 11 `const struct blit_ops *ops = &r2d_ops<CHIP>;` in `tu_clear_blit.cc` changed to `&r3d_ops<CHIP>` (Turnip d1c90a05, plugin bundle 4b71ca0e). The stuck IB now has `AHIS blits=0` (no TPL1_A2D_SRC_TEXTURE_INFO writes) — the A2D engine is not used at all.
- Result: `HANG st00800005 0/0/20000 ra6/a6 | ib1 25e3c000+0`, `accepted=3 retired=1 gpu=1/0`, `gpu-done=0`; screenshots `.cache/inputs/evidence/boot-cb-r3d/screen-90.png` / `screen-150.png` (1600x2560, 35857 B).
- Conclusion: the A2D/INT16 combination is not the cause. Any engine work (2D blit or 3D draw) fails to complete, while the pure `CP_MEM_WRITE` self test completes. The next area is the CP's common engine-launch path (SQE firmware/fwrev, draw launch, CP thread control/APRIV), not formats or the blit footer.
- Note: the Mac Mesa tree is currently the r3d-everywhere experiment; revert those 11 sites before any further 2D-path work.

## 2026-12-10 firmware comparison: ours is the same a650 set as gts's

- gts generates `package/GpuFirmwareA650.c` from the tablet's `/vendor/firmware`: `a650_gmu.bin`, `a650_sqe.fw`, `a650_zap.elf`; its own header says the tablet's `a650_sqe.fw` is byte-identical to alioth's (`scripts/gen-gpu-firmware-a650.py`).
- Ours: `package/GpuFirmwareA650.c` generated from alioth's `redwood_fw_a650.c` with the recorded vendor lengths — gmu 41548, sqe 31632, zap 13964. `GpuProbe.cpp:901-907` copies it to `CP_SQE_INSTR_BASE` (header dword skipped, 31628 bytes); the GPU row `sqe 31628/0` is the upload size and a zero mismatch index.
- The reference `native_adreno_sqe_firmware_image` (sheng kit, `qcom/a740_sqe.fw`) is not in this image (no firmware.S in the build tree); only the a650 array is linked.
- So firmware is not the difference. The next lead from the GPU row is the context report: `GPUCTX step 7 status 0 kit 0/0 routes 4 program 5/1/1 ttbr0 0 smr 00000000 s2cr 00000000` — the bring-up reports zero TTBR0/SMR/S2CR while four routes are claimed, and `sCR0=0x00270406` has USFCFG (bit 10) set. Chase the SMMU stream matching and the CP's ME/engine launch (gts has CP_SET_PSEUDO_REG/CP_CONTEXT_SWITCH_YIELD/SMMU table switch; ours is generation 6 and programs the context once).

## 2026-12-10 raw SMMU stream registers (boot-cb-spre)

- New capture (`native_gpu_smmu_pre/post`) reads the driver's own SMMU mapping: CR0, CR1/GBPA, IDR0, GFSR, SMR/S2CR of the four kGpuSlots {0,1,4,5}, and cb0 SCTLR/TTBR0.
- IDR0 = 0x4c017e06 -> bit 8 (EXIDS) = 0, so the kit writes SMR = 1<<31 | sid and S2CR = bank = 0. The readback after the first frame is exactly that: `smr=80000000,80000001,80000400,80000401 s2cr=0,0,0,0`, `cr0=00270406`, `gfsr=0`, `cb=00167, 6d053000, 00020001` (SCTLR/TTBR0 lo/hi).
- So the streams are valid (SMR.VALID set, sid 0/1/0x400/0x401 by slot), the context is enabled with a sane TTBR0, and nothing clears it after the first submission. The earlier `GPUCTX ... smr 00000000 s2cr 00000000` was the result struct's field, not a register value.
- The print prefers post over pre; pre was captured but not printed (UsbSmoke prints one). Next rebuild can print both, but the attach verifies these same values at bring-up, so pre == post.
- SMMU is not the cause. Back to the CP's ME/engine launch.

## 2026-12-10 gts vs our gen6 submission packets

- Present in both: `CP_ME_INIT` (0x48, a6xx form: mask 0x2f, 3 hardware contexts, 0x20000000, zeros — NativeAdrenoCpInit.cpp) and `CP_APRIV_CNTL` (0x844 = bits 6,5,3,2,1, GpuProbe.cpp hwInit). Both used by our image.
- gts-only packets: `CP_SET_PSEUDO_REG` (0x56; 12 dwords of (pseudo reg, addr lo, addr hi) for SMMU_INFO, NON_SECURE_SAVE, NON_PRIV_SAVE, COUNTER), `CP_SET_AMBLE` (0x55, KMD postamble + BIN/PRE/POST ambles), `CP_CONTEXT_SWITCH_YIELD` (0x6b), `CP_SMMU_TABLE_UPDATE` (0x53 in the context entry), and the timeline stamps (CP_REG_TO_MEM/CP_MEM_WRITE into stamp slots).
- All of them are preemption/timeline machinery: `setPreempt(record, smmu_info, bv_rptr)` requires KMD BOs (preemption record, SMMU info page, BV rptr) that our probe does not allocate. Linux a650 without preemption runs the plain a6xx_submit sequence we already emit, so none is a single packet to add.
- Next: compare the hw_init register set with gts's (CP_MISC_CFG, CP_SQE_CNTL, CP_MEMPOOL, CP_ME_CNTL, CP_ROQ/MEQ thresholds) for an engine-launch-affecting difference; the ring packets are not it.

## 2026-12-10 hw_init diff with gts + coherence A/B (boot-cb-noio)

- Extracted every `gw`/`gw64` register write from `package/GpuProbe.cpp` (ours) and `.cache/ref/UniXNU-gts7xlwifi/package/GpuProbe.cpp`: 41 registers, same set and same values (CP_MISC_CFG/CP_SQE_CNTL/CP_MEMPOOL/CP_ME_CNTL/ROQ/MEQ/RB/GRAS/SP included). gts's only extra write is `RBBM_SW_RESET_CMD (0x0043)=1 -> 0` in its reset/recover path, not hw_init. Nothing to add.
- Coherence A/B: image without `gpu-io-coherent=1`. Result: `gpu=0/0`, `cpu=5/0`, retired 5/5 — metal2vulkan refuses the device without `NativeAdrenoParamsOwnedCoherent` ("no bundled Vulkan device meets the runtime contract"), so the flag cannot simply be dropped.
- So the flag stays. The remaining coherence question is whether the kernel really maintains the client's HOST_CACHED BOs for the GPU (the driver comment records int-147: cacheable BOs made the first Turnip IB read as zeros to the GPU). Next experiment should keep OwnedCoherent and force per-submission clean/invalidate of every client BO, or map the client BOs write-combined for the GPU as the comment describes.

## 2026-12-10 forced clean/invalidate of every BO at submit: no change (boot-cb-clean)

- Added `elish-clean-all=1`: `NativeAdrenoVm::publishMapped` ignores the `coherentMapping`/`importedUntouched` skip and calls `publishForDevice` on every mapping, with counters (`native_adreno_clean_stats[0]=BOs, [1]=MiB, [2]=us`).
- Measured: the client's submissions clean **52 BOs / 205 MiB / ~8054 us (8 ms)** each; the first small submission 7 BOs / 0 MiB / 10 us. The cost is large but finite.
- Result: no change — `HANG st00800005 0/0/0 rbf/bf | ib1 25e3c000+0`, `accepted=3 retired=1`, `gpu-done=0`, screenshots unchanged (35857 B, 1600x2560). CPU-visible/GPU-visible staleness is therefore not the cause.
- Coherence is ruled out. Remaining: the CP's engine launch itself (or a hardware/firmware interaction we cannot see from the command stream).

## 2026-12-10 CP_SMMU_TABLE_UPDATE at the prologue head: worse (boot-cb-tbl)

- Inserted a single `CP_SMMU_TABLE_UPDATE` (0x53; TTBR0 lo, TTBR0 hi|ASID<<16, CONTEXTIDR 0, CONTEXTBANK 0) at the head of the generation-6 prologue, with cb0's own TTBR0/ASID (base 0x16d053000, ASID 2). CP_SET_PSEUDO_REG was not added (SMMU_INFO needs the preemption record/SMMU-info BO).
- Result: no frame was accepted at 30 s (`accepted=0`, `gpu=0/0`), and the capture was interrupted after ~30 s (REBOOT timed out, only a partial screenshot stream). So feeding the CB's TTBR0 to the CP's own table switch makes the board worse, not better.
- Disabled the call (kept the ring capability); baseline behaviour to be restored by the next build.

## 2026-12-10 preemption port: premise checked first

- gts's `NativeAdrenoRing::setPreempt` / `NativeAdrenoSubmit::setPreemption` have **no caller** outside their tests: gts's `package/GpuProbe.cpp` never enables preemption.
- The infrastructure is for preemption **between two rings** (a record of 4192 KiB + a 4 KiB SMMU info page per ring, `NativeAdrenoPreempt.h:17-18`); a single-ring board has nothing to switch between, and Linux's a650 without preemption runs the same a6xx_submit sequence we already emit.
- gts's own evidence (`docs/evidence/periph15-bootlog.txt:12`) shows `SWAP calls=1438 accepted=1 ... COPY calls=2 ... retired=1438` — the CPU/legacy display copy, no `gpu-done`, no Metal frame. So "gts renders and we do not" is not supported by its evidence.
- Decision: do not allocate/emit the preemption chain yet; step 1 would only add ~8 MiB of dead BOs. Verify the assumption (a gts boot that shows GPU frames) or compare kernel configuration/bring-up values instead.

## 2026-12-10 driver diff with gts: feature-level only

- `diff -u` of every shared Adreno650 driver file: largest deltas are the fft fork's own features (submit/coherence/pool: NativeAdrenoSubmit 781 lines, Publish 695, Vm 454, Ring 431, Memory 391, UserClient 303). The bring-up files that would gate engine launch are effectively identical: NativeAdrenoCpInit (same CP_ME_INIT 0x2f/3 contexts/0x20000000, only a `fenced` parameter and comments differ), GmuContext 28 lines, Service 43 (renames `sheng-gpu-*` -> `pipa-gpu-*`, pool default), Irq 28.
- No functional bring-up/config difference found that would stop the engines. The open question is whether gts's board actually renders; its only boot evidence shows CPU display copies.

## 2026-12-10 收尾（结论汇总）

见 `HANDOFF-2026-12-07.md` 新增的「2026-12-10 收尾」一节：四个已修 bug、已排除清单（每项都做过单变量上机）、剩余假设，以及最重要的前提修正——**gts 没有 GPU 出帧证据**（其 probe 不启用 preemption，已有 bootlog 只有 CPU 显示拷贝）。今晚不再开新实验。

## 2026-12-10 offline: umi / pipa / sheng GPU evidence

- **pipa (Xiaomi Pad 6) has GPU frame evidence**: `board.toml:243-263` — mode 12 + staged accelerator, "before APRIV the GMEM passes hung on CP_DRAW_INDX_OFFSET (UCHE_OOB_ACCESS); with it 40 scripted page turns over the home screen run at 40 to 54 frames a second", "the App Library page's full-screen pass went from 95 ms of GPU time to 2 ms, and the UI from 41 to 47 frames a second", "the plugin's scanout copy of a frame took 5 ms against 12 ms at 305 MHz". Args: `pipa-gpu=12`, `pipa-gpu-perf=7` (now the probe's default), `pipa-metal-withhold=apple-families` (probe default), `sheng-gpu-addon=1`, `sheng-fb-gpu=1`.
- **umi (Mi 10)**: `docs/validation.json` says `"gpu_acceleration": false`; no frame evidence.
- **sheng**: no docs/evidence and no `package/GpuProbe.cpp` (only AdrenoCompiler/PMU/PM4 probes); no frame evidence.
- pipa's `drivers/Adreno650` is an **empty submodule** in the ref, so its driver cannot be compared here. Its `package/GpuProbe.cpp` is the same lineage as ours: `hwInit`, APRIV (`0x844 = bits 6,5,3,2,1`), `pipa-gpu-perf` default 7, mode 12, withhold default are identical (diff is the probe's own SMMU write tests and the accelerator compile-out).
- Concrete gap: we never **read back** `CP_APRIV_CNTL (0x844)` after writing it; pipa's documented fix for "draw hangs" is that register. Next cheap check: add it to the CP row.

## 2026-12-10 pipa driver fetched + SQE differs (build-cb-sqe2, not yet booted)

- pipa's `drivers/Adreno650` fetched at its pinned commit `01db67e` (github xVanTuring/Adreno650, branch pipa). Against ours: Ring 35 diff lines (only our CP_SMMU_TABLE_UPDATE experiment + IB dump), Vm 15 (our clean-all experiment), Submit 150 (our diagnostics plus one real difference: ours submits `used = valid ? valid : requested`, pipa submits `buffer.bytes/4`). CpInit/Ring.h/Submit.h identical. So pipa's working board is **not** running a driver with engine-launch code we lack.
- **Firmware differs**: pipa's board.toml credits "linux-firmware's SQE". linux-firmware `qcom/a650_sqe.fw` is **31964 bytes, sha256 c863ceac3a823af215205d7803776bfdc68098c2c2a5d2fd05b4aa77cd336b4b**; our image embedded the K40/alioth vendor SQE (**31632 bytes**). Different images.
- `package/GpuFirmwareA650.c` sqe array replaced with linux-firmware's (gmu/zap unchanged); APRIV readback added to the CP row (`GpuProbe.cpp:784` writes `native_gpu_cp[13]=gpuRead(0x844)`, row prints `apriv %x`). Image `build-cb-sqe2` built.
- Boot blocked: the tablet is sitting in the earlier bad image's XNU (USB serial `QcomXnuUsbDebug` present, fastboot `1da8d60` absent), so the run script refuses. Need the tablet back in fastboot to measure `apriv` and the new SQE.
- Retry: CDC on 3-11, soft reboot returned `{"ok": false, "verb": "REBOOT", "error": "timed out"}` (`.cache/inputs/evidence/reboot-cb-sqe2/reboot.json:1`); fastboot still empty. QQ manual-fastboot notification sent successfully. No SQE2 boot or new frame evidence yet.
- SQE2 boot after manual fastboot: 120 s CDC capture completed (`.cache/inputs/evidence/boot-cb-sqe2/`). `xnu-usb.log:166` reports `CP ok step 7 sqe 31960/0 apriv 6e ... sub 2/2 ... busy 0` at 30 s; self-test `uc 36/36` at line 169. No HANG line in the capture, but no 120 s GPU snapshot either. Last frame row (line 842): `accepted=6 retired=4 gpu-done=0`. Screenshot `screen-90.png` (1600x2560). APRIV and new SQE upload verified; draw completion not demonstrated.
