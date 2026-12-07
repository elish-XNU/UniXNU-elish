# Elish bring-up checkpoint (2026-12-06)

This captures the experimental iPadOS 17.7.11 (21H461) board and diagnostic sources. It is not a release or a standalone build bundle.

Validated on the tablet: original iPadOS Setup Assistant reached its multilingual Hello screen. The successful image and same-boot evidence are recorded below.

Before the service policy comparison, the experimental AppleKeyStore state service stopped the observed `liveactivitiesd` trap from recurring. Three wait snapshots showed `liveactivitiesd` waiting on a synchronous CoreDuet context lookup. In the two later snapshots SpringBoard waited on `chronod` for its Widget extension subscription, and `chronod` waited synchronously in ActivityKit. Its receiver was not identified in those samples.

External source baselines for the saved patches and board files:

- UniXNU: `fdf81eaa832ce5c850d3c53c698407aa722a4653`
- AdrenoMetal: `85832c3afdbc289f95b1939cd47ef8c33d87d0d5`
- uefi-pipa: `1f6a1520f84c699a6f748e7b0b0ee72b79c7997b`
- UniXNU-umi: `3eb7257` (wait probes and launchd service policy from its validated Hello configuration)

The `run-owner-ui-service-policy` candidate keeps the same kernel and applies the `umi` policy to `db/com.apple.xpc.launchd/disabled.plist` on a copy of the 2 GiB RAM Data seed. The existing `disabled.migrated` marker and disabled `watchdogd` entry remain; the policy also suppresses `identityservicesd`, `locationd`, `CommCenter` and `bluetoothd`. Offline APFS and readback checks passed. On hardware, none of the four jobs appeared in the completed execution trace. Three wait samples still show `liveactivitiesd` waiting on CoreDuet and SpringBoard waiting on `lsd` in `LSCopyServerStore`. The 380- and 720-second frames show the Apple logo, and the trace contains no Setup or PreBoard exec.

For the receiver-side capture, `ELISH_UI_TRACE_FOCUS3=contextstored` and `ELISH_UI_TRACE_FOCUS4=lsd` select the two reply-side processes while retaining the `liveactivitiesd` and SpringBoard slots. The test image was repacked from the policy image and verified to differ only in the two boot arguments in `unixnu.toml`. Hardware validation requires an original `Setup` exec and a Hello framebuffer capture from the same boot.

In the completed receiver capture, all three samples show `lsd`'s main thread in `performJournalRecovery` and a worker parsing app bundles. The two later samples also catch the server request waiting explicitly for the LaunchServices database to finish seeding. In all three samples `contextstored` is in an EventKit calendar authorization call with the receive-side peer mapped to `calaccessd`. The 380- and 720-second frames show the Apple logo; the verified CDC trace has no Setup or PreBoard exec and the wait decoder accepted all 1,536 fields.

The solid-state comparison backports ShengUfs's existing medium property to elish's read-only UFS windows. It retained the same RAM Data, kernel arguments, display payload and UEFI image. On hardware, SpringBoard still waited for the LaunchServices store in all three samples. An `lsd` worker progressed from parsing a bundle plist to a container query (receive-side peer PID 62, `containermanagerd`) and then enumerating bundle resources. The 380- and 720-second frames were unchanged and no Setup or PreBoard exec was captured.

The extended run reuses that image and changes only three boot arguments: a 1,800-second reset and WAIT targets `containermanagerd` and `calaccessd` in the two slots alongside SpringBoard and `lsd`. Across the three samples, `containermanagerd`'s main thread stays in a run loop and `lsd`'s worker moves through bundle plist parsing, resource enumeration and executable bundle validation, while SpringBoard still waits for the store. `calaccessd` moves from CoreLocation authorization initialization to a birthday-calendar XPC wait; in the two later samples a background thread also has `lsd` as a receive-side peer candidate. All six verified frames through 1,740 seconds show the same Apple logo, and the complete CDC trace has no Setup or PreBoard exec. The run returned to fastboot at the configured deadline.

The successful comparison reuses the extended image and adds only `smp=1`, the ArmCpu boot argument for secondary startup. The FAT readback confirms that every file except `unixnu.toml` is identical. In generations 2 and 3, both SpringBoard and `lsd` are in their main run loops; the earlier boot without SMP still showed SpringBoard in `LSCopyServerStore` in all three samples. The exact number of online CPUs was not captured.

- Tested image: `/tmp/opencode/elish-ls-smp.IZP0Rm/boot.img`, SHA-256 `29cd2433ef3349399c2701d68000e1cb21ce53e0a785fa96a0caae96f802e99f`.
- Same-boot evidence: `/tmp/opencode/elish-kb.MazliK/`. The 1,973,032-byte CDC log contains `ELISH OWNER: exec pid=257 name=Setup`; the stock `/Applications/Setup.app/Info.plist` identifies its executable as `Setup` and its bundle as `com.apple.purplebuddy`. The CDC SHA-256 is `0aca55f72db5440f81260b5b42f37b6e8129f9364bed7bdb40c2c7f8ec3d8662`; all 1,536 WAIT fields verified.
- `screen-Setup-28s.png` shows the complete French greeting `bonjour` at 1600 × 2560. Its PNG SHA-256 is `b7e02c7f3477a9f3e465ec06940b1309b51bd804ecd4880868e59a93ab7903ce`. The later captures through 1,740 seconds show the greeting animation still running. The scheduled 200-second capture timed out.
- The run returned to fastboot at the configured reset deadline without partition writes. Setup was left incomplete; touch input, CPU count and unified log export were not validated. The root collector did forward launchd text over CDC.

## 2026-12-07: backlight hang, root collector restored

A whole-system hang appeared in every image that started the backlight service. The tablet reached the desktop about 214 s after boot, froze its last frame at 222 s and stopped answering the CDC control channel shortly after; the panel kept the boot logo. Builds 105 (ADSP mode 2) and 106 (ADSP mode 1) both died this way, so the ADSP start step was not the cause. Two runs of 105 and one of 106 show `ELISH BACKLIGHT: request value=1024` as the last backlight line, immediately before the display stopped presenting.

The bisect used one boot argument per run and a host-side liveness probe that sends a control-frame PING every 15 s:

| Build | Backlight | ADSP | Result |
| --- | --- | --- | --- |
| 105 | on | mode 2 | froze ~8 s after the desktop appeared |
| 106 | on | mode 1 | froze before the desktop |
| 107 | off | mode 1 | alive for 300 s, 18/18 PING replies, desktop visible |
| 109 | off | mode 2 | alive for 360 s, 22/23 PING replies (first attempt at 28 s predates the control socket) |

`build.sh` now passes `elish-backlight=${ELISH_BACKLIGHT:-0}`; the battery and speaker-amp probes in `package/ElishBacklight.cpp` still run, and `ELISH_BACKLIGHT=1` re-enables the service while it is being fixed. None of these runs wrote a partition.

The root collector had been dropped from the addon, not from the sources. With `elish-owner-log=1` the kernel loads `/private/var/ngpu/bin/adrenoprobed` as init (`bsd_init`, `zzzz-elish-owner-trace.patch`); when the binary is absent the log reads `owner log init unavailable; starting original launchd` and no collector exists. Build 109 restores `bin/adrenoprobed` (the daemon whose CDHash is already in the owner trust bundle) alongside the Metal plugin, the Setup preferences and the adsp/slpi firmware. On hardware the same boot shows `exec pid=1 name=adrenoprobed`, `exec pid=2 name=adrenoprobed` and `ELISH ULOG: root collector started`, so the collector runs as uid 0 without any jailbreak tooling.

- Tested image: `.cache/elish-cadence.fZS6Mt/build-109-root-collector/boot.img`, SHA-256 `faf0e677154126f947e7e794627973443fe2b342eafcd23ce2092c1ab51eeec3`.
- Same-boot evidence: `/tmp/opencode/elish-live.PxjyW0/` (360 s capture, 197,703 bytes of CDC output) and the desktop screenshot `/tmp/opencode/elish-shot.0FmyAN/screen.png` from the 107 run.
- GPU unchanged: every Metal user client open returns `0xe00002e2` and metal2vulkan publishes no device, so `gpu=0/0` and every frame is copied by the CPU into the scanout buffer (`copy-ticks` average ~30 ms per frame).

The measurement scripts were used with local firmware, SDK, driver archives, and RAM Data inputs. Those inputs, the generated `package/GpuFirmwareA650.c` vendor firmware arrays, build outputs and raw device logs are not included. The `device` directory also uses local links to the board's configs, drivers, kits, package and patches directories.
