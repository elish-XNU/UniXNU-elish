# UniXNU-elish

> **状态只写可核验的事实，每条都要能指到日志行、提交 sha 或 `文件:行号`。没有证据的推测一律不写进本文件。**
>
> 已核验（2026-12-10）：内核 `396610f6` 在 build-105 / 109 / 132 / 133 中是同一个二进制（各自 `boot.json` 的 `kernel_sha256`）。build-132 起 Metal 用户端打开返回 `0xe00002e2`，帧由 CPU 拷贝进扫描缓冲（`.cache/inputs/evidence/boot-132/elish-lines.txt`）。
> 未核验：build-105 曾出现 `gpu-done=33`（12-07 会话记录），未复验，也未定位其与当前差异的因果关系。
> 实验版本通过 `fastboot boot` 临时启动。干净克隆 + [外部输入表](#从干净克隆复现-build-132)可以逐字节复现 build-132；构建脚本已固定 ADT 随机种子与 FAT 时间戳，可用环境变量覆盖。

设备：小米平板 5 Pro Wi-Fi（codename `elish`，SoC **SM8250-AC / 骁龙 870**，Kona）。

## 当前真机进度

| 子系统 | 状态 | 实测结果 |
| --- | --- | --- |
| UEFI / XNU | 已启动 | 原厂 ABL 接受临时启动镜像，XNU 进入 BSD 初始化 |
| UFS / APFS | 已验证 | 原厂 OS 根卷只读挂载，SystemOS 挂载完成 |
| Data | 已验证（易失） | 2 GiB RAM Data 卷可写，重启后不保留运行状态 |
| 用户态 | 已到主屏幕 | 内核在 `elish-owner-log=1` 时以 addon 的 `/private/var/ngpu/bin/adrenoprobed` 作为 init，它拉起 collector 后 exec 原厂 `launchd`；SpringBoard、backboardd 运行，`Setup` 不启动 |
| 用户态 root | 已验证（实验） | 上述 collector 以 uid 0 运行并经 CDC 回传统一日志；不使用越狱工具。addon 缺这个二进制时内核回退到原厂 launchd（`owner log init unavailable`） |
| Adreno 650 | 未通过（有具体失败点） | 实测：`ELISH GPU DIAG ... res=e00002e2` 与 `ELISH SWAP accepted=5 gpu-done=0`（`.cache/inputs/evidence/boot-132/elish-lines.txt`）。`0xe00002e2` 由驱动在交出用户端之前返回，返回位置待定位（见 HANDOFF §5 未完成项）。历史对照：build-105 曾 `gpu-done=33`，未复验 |
| 显示 | 已验证 | 1600×2560 GOP 帧缓冲，2× UI 缩放；主屏幕、设置分栏与状态栏均能正常呈现 |
| Setup Assistant | 已跳过 | 内核在挂载 Data 后写入 `com.apple.purplebuddy` 等偏好并直达主屏幕；原厂 `Setup` 不再启动 |
| 用户态日志 | 部分通过 | root 采集器经 USB CDC 回传 launchd 文本；统一日志仍报 `OSLogStore missing` |
| 背光 | 暂时关闭 | 该服务启动后界面数秒内整机卡死（105/106 复现；关闭后 300 秒 18 次心跳全通）。构建默认 `elish-backlight=0`，`ELISH_BACKLIGHT=1` 可重新开启 |
| 触摸／实体键 | 已验证 | [NT36523 和 PM8150 按键](package/touch/README.md) 已接入；进入中文「外观」页，电源、音量＋、音量－的按下和松开均在 CDC 收到 |
| Wi‑Fi／蓝牙 | 内核栈已跑通 | [QCA6390](package/radio/README.md)：PCIe0 训练、四路供电、蓝牙 ROM/补丁固件；`elish-wifi=6` 时 ath11k 阶段 6 到达最后一步（网络类注册完成、`en0` 发布）。用户态 `wifid` 尚未接入 |

未传 `smp=1` 的 30 分钟对照轮中，SpringBoard 三批都在等 `lsd`，直到 1,740 秒仍是白苹果。同一内核、ADT 和 RAM Data 仅增加 `smp=1` 后，后两批采样中 `lsd` 与 SpringBoard 均已进入主 RunLoop，原厂欢迎页持续显示到最后一帧。该轮经 `fastboot boot` 临时启动，未刷写分区，未完成 Setup。实验性 AppleKeyStore 状态服务不提供 SEP 硬件数据保护。

实验源码及依赖版本见 [移植检查点](measurements/ufs-screen-only/ufs-usb-cdc/ufs-nop-usb/source-checkpoint/README.md)。仓库不包含原厂固件、生成的 GPU 固件数组、完整镜像或本地构建缓存；复现所需的完整清单见下一节。

## 从干净克隆复现 build-132

参考镜像 `build-132-coherent-fft/boot.img` 的 SHA-256 是
`f34c64561840347956de448059facde3ea6688e9e531518d463752b411a612c0`（203,493,376 B）。
build-129/130/131/132 共用同一个内核（`kernel.macho` = `ae06b3cf…`，`boot.json` 的
`kernel_sha256` = `396610f6…`）；build-132 本身是 payload-only 重建。

克隆只带源码与脚本，逐字节复现还需要下表的外部输入（体积为本机实测）：

| 输入 | 大小 | 获取方式 | 放置位置 |
| --- | --- | --- | --- |
| 主机工具链 | 606 MB | `sudo UniXNU/scripts/linux/setup-toolchain.py <repo>/measurements/qemu-baseline/host/unixnu-linux`；它会安装 `/usr/bin/{xcrun,plutil,codesign}` shim | `measurements/qemu-baseline/host` |
| `uefi-elish` | 2.7 GB | `git clone https://github.com/elish-XNU/elish-uefi.git` @ `295859b` | 仓库根 `uefi-elish/` |
| 原厂 kernelcache | 46 MB | 从 iPadOS 17.7.11（21H461）IPSW 取 `kernelcache.release.ipad7.decompressed` | `measurements/qemu-baseline/source-trial/ipsw/21H461/` |
| `.cache/inputs` | 154 MB | 见 `HANDOFF-2026-12-07.md` §2.2（UFS/verified-root/virtio/data/addon/qca/DSP 固件/sdk/adreno650） | `.cache/inputs/` |
| `.cache/ref` | 482 MB | `UniXNU-umi`、`UniXNU-sheng`、`UniXNU-gts7xlwifi`、`fft-adreno650`、`QcaBluetooth`、`Ath12kWifi-28de` 等 | `.cache/ref/` |
| `usb-source` | 1.1 MB | QcomXnuUsbDebug 模块快照 | `.../ufs-nop-usb/.cache/usb-source` |
| `GpuFirmwareA650.c` | 262,795 B | 由文件头记录的 K40 工作区数组生成 | `package/` |
| `ram-block` 归档 | 1.3 MB | 从早期构建树复制 `build/ram-block/` | `out/elish/tree/build/ram-block` |
| `.config` | 3,460 B | `unixnu defconfig elish_ufs_defconfig`（见下） | `out/elish/.config` |
| 未提交补丁/脚本 | 188 KB | `elishxnu/UniXNU` 工作树的 9 个补丁 + 6 个脚本；文件名见 `HANDOFF` §6.5 | `UniXNU/` |
| 参考内核 | 147 MB | build-129..132 共用的 `kernel.macho` + `kernel.json` | `out/elish/kernel/` |
| bwrap shims | 488 KB | 现有 `.cache/bwrap-shims`（`tcsh`/`sdk`/shim） | `.../ufs-nop-usb/.cache/bwrap-shims` |

payload-only 复现（与 build-130/132 的实际生成方式一致）：

```bash
git clone -b repro-verify --recurse-submodules \
  https://github.com/elish-XNU/UniXNU-elish.git elish-repro
cd elish-repro
D=measurements/ufs-screen-only/ufs-usb-cdc/ufs-nop-usb

# 1) 设备仓库覆盖层（参考构建也依赖这组符号链接）：
for n in drivers configs kits package patches; do ln -s "$PWD/$n" "$D/device/$n"; done

# 2) 外部输入：已有持久目录时直接符号链接，不要复制大文件（路径按本机替换）：
ln -s /path/to/elishxnu/.cache/inputs .cache/inputs
ln -s /path/to/elishxnu/.cache/ref .cache/ref
ln -s /path/to/elishxnu/uefi-elish uefi-elish
ln -s /path/to/elishxnu/measurements/qemu-baseline measurements/qemu-baseline
ln -s /path/to/usb-source "$D/.cache/usb-source"
ln -s /path/to/bwrap-shims "$D/.cache/bwrap-shims"
ln -s /path/to/GpuFirmwareA650.c package/GpuFirmwareA650.c
cp -a /path/to/ram-block measurements/ufs-screen-only/out/elish/tree/build/ram-block
# 未提交补丁/脚本：按 HANDOFF §6.5 的清单复制到 UniXNU/ 工作树。

# 3) 生成配置：
( cd UniXNU && ./unixnu defconfig elish_ufs_defconfig \
    -D ../measurements/ufs-screen-only/ufs-usb-cdc/ufs-nop-usb/device \
    --out ../measurements/ufs-screen-only/out )
# 4) 放入参考内核：
K=measurements/ufs-screen-only/out/elish/kernel
mkdir -p "$K"; cp /path/to/kernel.macho "$K"/kernel.macho; cp /path/to/kernel.json "$K"/kernel.json
# 5) 复制 .cache/inputs/scripts/build-132.sh 到克隆，改 cd 与 --output，并加 ELISH_PAYLOAD_ONLY=1：
ELISH_PAYLOAD_ONLY=1 bash ./build-132-local.sh
sha256sum /path/from/--output/boot.img   # f34c6456…12c0
```

`build.sh` 现在默认固定：

- `ELISH_ADT_RANDOM_SEED`（ADT `/chosen/random-seed`，默认 build-132 的 64 字节参考值）；
- `SOURCE_DATE_EPOCH`（FAT 卷标时间戳，默认 `1796657412` = build-132 的构建时刻）。

两者都可用环境变量覆盖；生产/非复现构建应给 `ELISH_ADT_RANDOM_SEED` 换成新随机值。
`ELISH_PAYLOAD_ONLY=1` 跳过内核重建，复用 `out/elish/kernel/` 里的内核。

> 完整内核重建（不带 `ELISH_PAYLOAD_ONLY=1`）现在可以从干净克隆跑通：`build.sh` 在缺少
> 编译记录时会先跑一次 bootstrap，且补丁器在每次进入时按倒序撤销已应用补丁、再按名字重放，
> 因此 bootstrap 与正式两遍是幂等的（UniXNU `scripts/build-xnu-4k-baseline.sh`）。
> 但完整重建**不保证与参考镜像字节一致**：参考内核的版本串是
> `Darwin Kernel Version 23.6.0: Sun Dec 6 19:55:07 HKT 2026`，当前工作树的补丁在其后仍有
> 新增/修改，`KERNEL_BUILD_DATE` 与构建路径也不同。逐字节复现仍走 payload-only + 参考内核；
> 完整重建用于验证构建能跑通并产出 boot.img。细节见 `HANDOFF` §6.6。

## 历史移植准备资料（以下为 2026-10-23 前期规划）

以下章节保留前期板级取证、配置设计与分阶段验收条件，历史 TODO 和预期结果不代表当前真机状态。

参考实现：[UniXNU-sheng](https://github.com/UniXNU/UniXNU-sheng)（唯一完整样例，SM8550）、
[UniXNU-pipa](https://github.com/xVanTuring/UniXNU-pipa)（小米平板 6，**同 SoC**，无实机准备的最小仓库）、
[reAAAq/UniXNU-umi](https://github.com/reAAAq/UniXNU-umi)（小米 10，**同 SoC 且真机跑通**：UEFI 菜单→UFS 根卷→launchd→持久 Data）、
[ht94911/UniXNU-cas](https://github.com/ht94911/UniXNU-cas)（小米 10 Ultra，SM8250，UEFI/菜单真机验证）。
数值取证笔记：[../astide-notes.md](../astide-notes.md)；同 SoC 端口经验：[umi-cas-learnings.md](umi-cas-learnings.md)；
路线图：[../porting-plan.md](../porting-plan.md)。

---

## 1. 为什么 elish 的起点比 sheng 好

- **elish 与 pipa 是同一颗 SoC**（SM8250-AC / 骁龙 870）。GIC 地址、timebase、核心编号、DRAM base 等 SoC 级常量
  引用 pipa 从公开 `sm8250.dtsi` 摘出的值，不需要逆向。
- pipa 证明了**最小可开工的板级仓库只有 20 个文件**，它的 UEFI 适配只在 `uefi-sheng` 之上改了 4 个文件
  （`pipa.dsc` / `pipa.fdf` / `Include/DXE.inc` / `Resources/Configs/pipa.toml`），并复用了 shengPkg 的
  `ShengBootMemoryDxe`（从设备树取范围，跨板通用）。
- **私钥材料已不再是阻塞**：`UniXNU/scripts/build-original-system-trust.py`、`make-owner-trust-bundle.py`、
  `prepare-owner-data-fixture.py`、`build-owner-os-policy.py` 都在公开仓库里；平台种子本地生成；
  Mac-only 步骤可跑在 GitHub macOS runner 上。
- **同 SoC 已有真机证明**：umi 在 SM8250 上跑到了 Hello/Setup Assistant + 持久 Data（`docs/validation.json`：
  `setup_ui` 由机主确认、`full_boot_readback_verified=true`、8 核在线），
  **且它把 SM8250 可用的 boot image 布局（header_version=1/4096/0x8000/0x1e00000）与 8 核 cpu_regs 直接公开了** ——
  这两项已被我们采用。
- **elish 的一手材料比预想的多**（`../astide-notes.md` 全篇）：
  - 内核/设备树：`AstideLabs/android_kernel_xiaomi_sm8250`（pin `4ae1f1e4c89c`）+ 上游 LineageOS 树；
    `elish-sm8250.dtsi`、`elish-pinctrl.dtsi`、`elish-sm8250-overlay.dts`（board-id `<46 0>`，elish 是 `<47 0>`）。
  - 触摸：**Novatek NT36523**（`CONFIG_TOUCHSCREEN_NT36523_HOSTDL_SPI=y`），SPI `qupv3_se4_spi`、CS 0、
    19.2 MHz、IRQ `tlmm 39`、无 reset GPIO、`swrst 0x03F0FE`/`rd-fast 0x03F310`、
    固件名 `novatek_nt36523_k81_fw01.bin`（回退 `novatek_ts_fw_k81.bin`）。
  - 面板：k81 双 **CPhY**（`dsi_k81_42_02_0a` 默认 / `dsi_k81_35_02_0b`），每 DSI 800×2560、120 fps、3 lane、
    供电 vddio 1.88 V / enp 5.5 V / enn 5.5 V；背光 KTZ8866（I2C 0x11，panelid GPIO 38）。
  - UFS：`ufshc@0x1d84000`（ICE 0x1d90000、PHY 0x1d87000）、**IRQ SPI 265**、2 lane、ref 19.2 MHz、
    PHY = **QMP v4**；splash 保留区 **0x9c000000 + 0x2300000**。
  - 官方固件包（hyperos.fans 等有 `elish`/`elish` 机型页）：用于取 `dtbo`/`dtb`，以及
    `xbl`/`uefi` 镜像 → 用 UEFIReader 提取厂商 DXE 驱动（`Binaries/<device>/` 的来源）。

## 2. 可以离线完成 vs 必须上机

| 工作 | 离线（无平板） | 必须上机 |
| --- | --- | --- |
| 环境准备、克隆仓库、跑 QEMU 参考 | ✅ | |
| UEFI 平台包（`elishPkg` 的 DSC/FDF/ACPI）骨架 | ✅（照 pipaPkg 改） | 需实机验证 |
| `board.toml` 数值（splash 0x9c000000、面板几何、触摸 SPI/IRQ、board-id/msm-id、bootimg 布局、6 个 IPSW pin、8 核 cpu_regs） | ✅ **本次已填** | |
| `[kernel] archives` / 四阶段 defconfig / preflight 脚本 | ✅ **本次已填** | |
| `[userdata] first/last_lba`、`[payload] dram_size`、实际面板变体、UFS 实测 gear、`fastboot getvar` | ❌ | ✅ `sgdisk -p`、`/proc/iomem`、dtbo、getevent… |
| 内核/owner 链/payload 的通用部分 | ✅（可在 QEMU 上验证） | |
| `fastboot boot` 迭代固件 | ❌ | ✅ |
| userdata 刷写、首次启动、桌面 | ❌ | ✅ |
| UFS / 显示 / 触摸 / GPU 驱动 | 只能写代码与静态检查 | ✅ 全部验收 |

## 3. 分阶段 defconfig（`configs/`，四份**累积**配置）

| 文件 | 阶段 / 进入条件 | 期望验收（官方 bring-up 阶段，`docs/zh/porting/bring-up.md`） |
| --- | --- | --- |
| `elish_defconfig` | **阶段 1 内核入口**：无前置条件 | stock ABL `fastboot boot` 成功、framebuffer/串口有输出、UniXNU 菜单出现（`UNIXNU:`）、DarwinBoot 打印地址后退出 boot services、内核入口探针/panic 屏可见（**无 root 卷**） |
| `elish_ufs_defconfig` | **阶段 2 UFS 根卷**：阶段 1 实机通过 + NativeUfs 的 SM8250 寄存器改写完成 | 块设备/负载卷可见、UFS 控制器与 PHY 初始化日志、APFS 卷挂载；`+NATIVE_UFS=y`、`+SMMU4K_PROBE=y` |
| `elish_display_touch_defconfig` | **阶段 3 显示+触摸**：阶段 2 通过 + 选定"继承 ABL 帧缓冲"路线 | 面板保持点亮、菜单可点、内核控制台可读；触摸出现输入设备与**物理触点坐标**（区分"HID 挂载"与"物理触点"，umi 的判据）；`+NATIVE_LEGACY_DISPLAY=y`，触摸开关待核对真名 |
| `elish_owner_defconfig` | **阶段 4 owner 链**：阶段 3 通过 + 公开脚本生成 owner 材料 + userdata LBA 实测 | `VERIFIED_ROOT_PROBE` 通过、Data 卷挂载且**重启后仍在**、launchd 起来、Setup Assistant 出现、BOOT_PROGRESS 有输出；`+VERIFIED_ROOT_PROBE/OWNER_*/BOOT_PROGRESS/SOURCE_MOCKFS/NATIVE_RAM_BLOCK` |

`scripts/check-elish.py` 会强制：四份文件都存在且**逐级包含**、阶段 1 不得出现 SM8550/后续阶段开关、
阶段 4 必须包含整条 owner 链、每一阶段都必须带最小集（11 个通用开关）。

## 4. 与 umi 的对照：**umi 有、我们不能直接照抄**的项

（完整版见 [umi-cas-learnings.md](umi-cas-learnings.md) §2；这里是红线摘要）

| umi 的做法 | elish 为什么不能抄 |
| --- | --- |
| 触摸 = ST FTS（`fts_521`/`ftsCore`）、native GPI DMA I²C、先拉 PM8150B GPIO5 常开轨 | elish 是 **Novatek NT36523 / SPI / 19.2 MHz / IRQ tlmm 39 / 无 reset GPIO / 无该 PMIC 轨**；变体判定靠面板 vendor info `lockdown[1]` |
| `[userdata] first_lba=0x2c0000 / last_lba=0x3b51ffa` | 分区表逐机逐容量实测（umi 自己写了 "Do not copy sheng's partition LBAs"）；我们保持 `0x0`+TODO |
| `dram_size = "0x2f9900000"`（12 GiB 机型的 3 段 bank 之和） | elish 是 6/8 GiB 版本，bank 未知 → TODO |
| `ENABLE_SECUREBOOT="0"`、`DEVICE_MODEL="0"` | 固件签名策略选择，不是硬件事实；我们保持 sheng 的 `"1"`，但记录"卡校验时可降到 0"的先例 |
| `umi_defconfig` 把功能开关全 `=n`，功能靠 `build_umi_xnu.py --profile phone` 逐级加 | 我们走**四个累积 defconfig 文件**（更显式、可离线评审）；不要把 umi 的 `=n` 误读成"功能不存在" |
| `CRYPTO_BOOTSTRAP="source"`（最小基线） | 我们与 pipa/sheng 一致用 `"prelinked"` |
| 大量本地生成记录（ABI 元数据、参考 Mach-O、Data seed、XBL import manifest）不进 git | umi 自称 "Full reproduction is not yet a single clean-clone command"；我们也要如实列出"必须自备"的输入 |
| `Mac-Bash3.patch` / `Dxe-Trace.patch` / `Display-Services-Trace.patch` | 前者是宿主 macOS 兼容，后两者是调试探针；核心 6 条清单（Mu-Silicium 上游 5 + Gic-Spurious）已单独列出 |
| **`source-lock.json`：四个 checkout 钉 SHA，且警告 "Do not substitute current upstream main"** | 这条**必须学**：current UniXNU main 的 686 个路径里已无 `build-arm-driver.py`/`build-link-stubs.py`/`build-platform-power.py`（本次 API 核实），它们现在由 UniXNU-sheng 提供 |

## 5. 目录

| 文件 | 状态 | 说明 |
| --- | --- | --- |
| `board.toml` | **pre-dump 完成态** | 已填：6 个 IPSW pin、`[kernel] archives`（9 条，pipa 模板 + pin 告警）、`[bootimg.image]`（umi 实机值）、`[[bootimg.dtb_node]]` splash（0x9c000000+0x2300000）、`[payload.adt]`（8 核 cpu_regs、psci smc）、`timeout=-1`、六补丁清单注释。剩 2 个 `TODO(elish)` |
| `configs/elish_defconfig` | **阶段 1** | 最小首启集（11 个通用开关 + 两个 `=n`），带进入条件/验收注释 |
| `configs/elish_ufs_defconfig` | **阶段 2** | +`NATIVE_UFS`、+`SMMU4K_PROBE`，文件头写明 SM8250 的 UFS 全部常量来源 |
| `configs/elish_display_touch_defconfig` | **阶段 3** | +`NATIVE_LEGACY_DISPLAY`；触摸开关真名待核对（文件内有核对命令） |
| `configs/elish_owner_defconfig` | **阶段 4** | +owner 链 9 项 + `SOURCE_MOCKFS`/`NATIVE_RAM_BLOCK` + Data 卷 UUID 占位 |
| `scripts/make-elish-adt.py` | **可用（task-19：pipa 结构 + elish 常量）** | SoC 常量（DRAM base、arm-io 0x17000000/0x08000000、GIC 0x17a00000/0x17a60000、timebase 19200000、A55/A77 分裂点 0x400）与捐赠身份常量（iPad7,1/J120/2732/P3/hold-voldown-volup）**全部内置**并逐条写出处；**只对 `--dram-size` 拒绝**（0/缺失 → exit 2 + 测量命令）。其余五个旧必填项变成可选覆盖项 |
| `scripts/check-elish.py` | **已扩展（含期望集合门）** | 校验：占位符、IPSW pin 数量、`[kernel] archives` **应有 9 条一条不缺**（`ARCHIVES_REQUIRED`；缺任一条报 `Missing archive: <name> (no builder makes it, supply the archive)`）+ `--tree` 逐条解析、四阶段累积性、preflight 路径、六补丁清单（`--uefi`）、bootimg header_version/pagesize、splash 区域、ADT 断言（psci/cpu_regs/owned_memory）。自测：删除 0/1/4 条 → exit 0/1/1 |
| `scripts/build-elish-uefi.sh` | 骨架 | 固件迭代回路（参照 pipa 的 `uefi-round.sh`）；P1 时应加 pin 守卫 |
| `scripts/make-trust-bundle-from-members.py` | **可用（合成数据正反向测试通过）** | 从驱动已提取的两个 trustcache 成员组装 original-static-system bundle（等价于上游脚本但不需要 6.4 GiB 整包 IPSW），并用三段哈希自校验（`da88460e…`/`d121ba89…`/白名单 `7416ca4f…`）。云端 payload 构建靠它 |
| `scripts/fetch-elish-dts.py` | **可用（双来源，已实跑验证）** | `--source {astide,lineageos}`（默认 astide，pin `4ae1f1e4c89c`）→ 抓闭包 → 编译 kona-v2.1 基座 + elish overlay → 合并 `out/<source>/elish.dtb` |
| `umi-cas-learnings.md` | **新增** | 同 SoC 真机端口 umi/cas 的可复用做法、不可照抄项、pin 告警的独立核实、cas 的 EFI-only 工具清单 |
| `package/` `patches/` `kits/` `drivers/` | 占位 | 前期不需要 |

## 5b. `[kernel] archives` 的 9 条构建器：谁提供、从哪里取（task-18 ③）

**没有任何单一仓库能提供全部 9 条。** 下表是 2026-10-23 逐仓 API 核实的结果（"—" = 该仓没有这个文件名）：

| builder | UniXNU main | UniXNU-sheng | UniXNU-umi | UniXNU-pipa | 我们从哪里取 |
| --- | --- | --- | --- | --- | --- |
| `build-corecrypto-14.py` | ✅ | — | — | — | main |
| `build-corecrypto-14.py --namespace` | ✅ | — | — | — | main |
| `build-arm-driver.py` | — | ✅ | ✅（名为 `build-umi-arm-driver.py`） | ✅ | pipa（条目名一致） |
| `build-native-aes-bindings.py` | ✅ | — | — | — | main |
| `build-libpthread-kernel.py` | ✅ | — | — | — | main |
| `build-link-stubs.py` | — | — | — | ✅ | **只有 pipa** → 必须 vendored |
| `build-platform-power.py` | — | —（sheng 名为 `build-sheng-platform-power.py`） | —（umi 名为 `build-umi-platform-power.py`） | ✅ | **只有 pipa** → 必须 vendored |

**按 pin 解析的具体步骤**（官方 resolution order：`docs/zh/porting/device-repository.md:23,273`）：

1. 写 `source-lock.json`（照 umi 的格式：UniXNU / uefi-elish / Mu-Silicium base / UniXNU-sheng 四个 SHA）
   并用 `unixnu.lock` 固定依赖源；**不要用最新 upstream main**（main 的 686 个路径里已无
   `build-arm-driver.py`/`build-link-stubs.py`/`build-platform-power.py`）。
2. 建树：`./unixnu defconfig elish_defconfig -D ../UniXNU-elish` → 设备仓库同名模块以符号链接进入
   `out/elish/tree/`，**设备仓库覆盖基础仓库**；`unixnu status` 标记本地模块与未固定锁文件。
3. 逐条解析顺序：`out/elish/tree/scripts/<builder>`（设备仓库覆盖层）→ UniXNU `scripts/<builder>` →
   该板用到的驱动/feeds 仓库 `scripts/<builder>`。
4. 把只存在于 pipa 的两条（`build-link-stubs.py`、`build-platform-power.py`）**复制进本仓库 `scripts/`**
   （保留出处与许可），条目名不变即可被第 3 步第一层解析。
5. 验证：`python3 scripts/check-elish.py --tree out/elish/tree` 必须 0 error（同时检查"能解析"与"9 条不缺"）。

## 5c. ADT 生成器：什么内置、什么仍要测量（task-19）

**背景**：云端 payload 跑通了 IPSW → trust bundle → kernel → prelink → panic 屏补丁，最后**卡在 ADT 生成** ——
旧脚本要求 5 个 CLI 参数（`--armio-base/--root-compatible/--product-name/--artwork-device-subtype/--button-names`），
而构建驱动 `UniXNU/scripts/unixnu/payload.py` 只传
`--dram-size/--owned-memory-size/--root-match-volume-uuid/--chip-id/--cpu-regs/--psci-method/--unique-chip-id/--trust-cache/--ipad-identity`。
现在**照 pipa 的做法把这些值内置**（仍可命令行覆盖），改成"驱动那组参数就能出 ADT"。

| 类别 | 值 | 出处 |
| --- | --- | --- |
| SoC 常量（内置） | DRAM base `0x80000000` | astide `kona.dtsi:374`（首个保留区 @0x80000000） |
| | arm-io `0x17000000` / size `0x08000000` | pipa `make-pipa-adt.py:28-29`；GIC 在该窗口内 |
| | GICv3 `0x17a00000/0x10000` + `0x17a60000/0x100000`，stride `0x20000` | astide `kona.dtsi:643-650` |
| | timebase `19200000` | astide `kona.dtsi:704`（`arch_timer clock-frequency`） |
| | 核编号 `0x000..0x700`，A55/A77 分裂点 `0x400` | astide `kona.dtsi:59-244` + `cpu-map :267-302`（cluster0 = CPU0..3） |
| 捐赠身份（内置） | `model iPad7,1`、`target-type J120`、`product-name "iPad Pro (12.9-inch) (2nd generation)"`、`artwork-device-subtype 2732`、scale 2、gamut P3、fallback `iPad6,7`、thin-bezel 1 | 未修改的 iPad7,1 镜像身份；pipa `:121-122,169-181` |
| | `button-names hold/voldown/volup`、`home-button-type 2`、无 `menu` | 平板无 Home 键；同 sheng/pipa（可用 `getevent -pl` 复核，不阻塞） |
| 仍需实测（**唯一拒绝项**） | `--dram-size`：0 或缺失 → **exit 2**，打印 `adb shell su -c 'cat /proc/iomem'` | elish 有 6/8 GiB 两版；board.toml 里现为 `0x0`，**不猜** |
| 驱动传入 | `--owned-memory-size/--root-match-volume-uuid/--chip-id(0x164)/--cpu-regs/--psci-method/--unique-chip-id/--trust-cache/--ipad-identity/--packed-data-ramdisk` | 见上 |

`check-elish.py` 现在会**真的跑一遍**：用驱动那组参数生成 ADT → 逐字节解析校验（根节点、8 个顶层节点、
`/chosen` 的 dram-base/size/chip-id、`/cpus` 的 Affinity1 集合、`/arm-io` ranges、`/product/model`），
再跑一次 `--dram-size 0x0` 断言它必须失败且打印测量命令；并静态核对内置常量与"五个选项不得 required"。

## 6. 开工顺序（最小路径）

```sh
# 0. 环境（Mac 或 GitHub macOS runner；umi 记录 Linux 未 qualify）
brew install llvm lld cmake ninja mtools dtc qemu

# 1. 克隆并**按 pin** 建树（不要用最新 main：见 umi-cas-learnings.md §3）
git clone --recurse-submodules https://github.com/UniXNU/UniXNU
git clone https://github.com/xVanTuring/UniXNU-pipa        # 同 SoC 参照
git clone https://github.com/xVanTuring/UniXNU-qemu        # 无硬件参照
git clone https://github.com/reAAAq/UniXNU-umi             # 同 SoC 真机参照（只读）
git clone https://github.com/ht94911/UniXNU-cas            # EFI-only 参照（只读）
# 本骨架改名后放在 UniXNU 旁边：../UniXNU-elish
# UEFI：复制 uefi-pipa 为 uefi-elish，再改 elishPkg

# 2. 离线自检（不需要平板，先跑这一步）
python3 scripts/check-elish.py                      # 期望：0 error / 2 TODO
python3 scripts/check-elish.py --tree <build-tree>  # 期望：9 条 archives 全部能在树里找到构建器
python3 scripts/check-elish.py --uefi ../uefi-elish # elishPkg + 六补丁清单

# 3. 离线：先让通用部分在 QEMU 上跑通
cd UniXNU && ./unixnu defconfig qemu_defconfig -D ../UniXNU-qemu
./unixnu build package kernel -D ../UniXNU-qemu
python3 out/qemu/tree/scripts/run-qemu.py --display cocoa

# 4. 上机测量（把两个 TODO 填掉），然后按阶段推进
#    adb shell su -c 'sgdisk -p /dev/block/sda'  → [userdata]
#    adb shell su -c 'cat /proc/iomem'           → [payload] dram_size
./unixnu defconfig elish_defconfig -D ../UniXNU-elish          # 阶段 1
./unixnu fetch -D ../UniXNU-elish
./unixnu ipsw fetch -D ../UniXNU-elish
./unixnu build kernel -D ../UniXNU-elish
./unixnu build package -D ../UniXNU-elish
UNIXNU_UEFI=../uefi-elish ./unixnu build firmware -D ../UniXNU-elish
./unixnu build payload -D ../UniXNU-elish \
  --unique-chip-id "$(cat .cache/platform-seed)" --trust-cache <bundle> --data-ramdisk <seed>
./unixnu bootimg -D ../UniXNU-elish --uefi ../uefi-elish --dtb <elish.dtb>
# 阶段 2/3/4：把 board.toml 的 [kernel] defconfig 换成对应文件（或 --defconfig），
#            并把该阶段新开的归档构建器加进 [kernel] archives。
```

## 7. 红线（不要做）

- **不要**把 sheng 的 `NATIVE_UFS` / `NATIVE_ADRENO` / `OWNER_*` 配置直接打开：UFS 驱动是 SM8550 寄存器、
  GPU 套件是 Adreno 740、owner 链需要 owner 签名策略。阶段 1 全部关闭（`elish_defconfig` 已如此）。
- **不要**照抄 sheng 的 `sheng-*` 内核参数（除 `sheng-pmgr=2`，它不访问硬件）；`armcpu-spi-ipi` 是 SM8550 特性。
- **不要**照抄 umi 的触摸路径（ST FTS / PM8150B GPIO5）到 Novatek SPI 上。
- **不要**用最新 upstream `main` 替代 pin（umi 的告警，我们已独立核实）。
- **不要**在没有备份的情况下 `fastboot flash userdata`：它会抹掉 Android 数据。
- **不要**把 GPU 放进第一个里程碑：umi（同 SoC）的 `validation.json` 记录 `gpu_acceleration=false`。

## 8. 许可

BSD-2-Clause-Patent（与 UniXNU / UniXNU-sheng 一致）。骨架由 task-7 生成，task-16 升级为 pre-dump 完成态；
数值来源见 `../astide-notes.md`、`../uefi-prereq.md` 与本仓库内注释。

## 7. 上机工具（`tools/`）

| 脚本 | 用途 |
|---|---|
| `tools/elish-probe.sh` | 一次性采集 M1–M9（sgdisk / /proc/iomem / dtb / dtbo / getevent / wm size …），产出 `summary.json` + `NOTES.md`，并把关键值直接打到屏幕。**所有 adb/fastboot 调用都带超时**；没有 fastboot 设备时不会卡在 `getvar`。用法：`sudo bash tools/elish-probe.sh`（或 `SKIP_FASTBOOT=1` / `--fastboot-only`） |
| `tools/elish-fill.py` | 把 `summary.json` 回填进 `board.toml` 的 TODO（只填真测到的值，其余保留 TODO）。用法：`python3 tools/elish-fill.py --probe <probe 输出目录> --skeleton .` |
| `tools/evidence-hash.sh` | 证据包：把一次上机尝试的日志/照片与对应 boot image 的 SHA-256 绑定（官方 `guide/debugging.md` 的要求） |

采集完并把 `[userdata] first/last_lba`、`[payload] dram_size` 填好后，删掉 board.toml 里那两行 `TODO(elish)`，`check-elish.py` 应变成 **0 TODO**。

> **数值来源与验证状态**：见 [provenance.md](provenance.md)。同 SoC 的 pipa 端口**从未上机、也从未真正编译过**（官方原文 "Nothing has run on a pipa."，且其 defconfig 缺 `CONFIG_XNU_BUILD_ARCHIVES`），所以每一项都标了来源与验证等级。
