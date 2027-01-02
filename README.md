<div align="center">

# xiaomi-pad-6pro-macos-turbo

小米平板 6 Pro（`liuqin`，Snapdragon 8+ Gen 1 / SM8475，Adreno 730）**原生 macOS 27.3（`26C5035r`，16 KiB 页）性能强化与社区全功能整合分支**。

不是虚拟机、远程桌面或模拟器：macOS 的 XNU 内核直接运行在平板裸机硬件上。

[![许可](https://img.shields.io/badge/license-BSD--2--Clause--Patent-blue)](LICENSE) ![macOS](https://img.shields.io/badge/macOS-27.3_26C5035r-lightgrey) ![SoC](https://img.shields.io/badge/SoC-SM8475_Adreno_730-orange) ![设备](https://img.shields.io/badge/device-Xiaomi_Pad_6_Pro_(liuqin)-FF6900)

[项目定位与来源声明](#项目定位与来源声明) · [本分支核心特性](#本分支核心特性) · [支持状态](#支持状态) · [安装与更新](#安装与更新) · [关于双系统](#关于-mac--android-双系统) · [更新记录](CHANGELOG.md) · [完整来源与致谢](CREDITS.md)

</div>

---

## 项目定位与来源声明

> **请先阅读（避免任何误解）：**
>
> 1. **开源派生关系完全透明**：本项目以 [`fangjiejiee/xiaomi-pad-6pro-2-macos`](https://github.com/fangjiejiee/xiaomi-pad-6pro-2-macos)（`0.5.26`）为上游基线，在此基础上**整合了社区多个优秀开源项目的实机硬件适配与驱动优化**，并叠加了本仓库针对 SM8475 / Adreno 730 的底层性能工程。
> 2. **绝不抹去原作者署名与许可证**：每一处参考、移植或合入的外部代码均保留其原始 SPDX 许可头与来源说明，逐项登记在 **[CREDITS.md](CREDITS.md)**。如发现任何署名遗漏、表述不准确或授权疑问，请直接提 Issue，我们会第一时间更正或处理。
> 3. **100% 合法底层工程，绝无作弊或虚假优化**：所有性能提升均来自真实硬件能力开启（2 MiB GPU LLCC、Adreno 730 硬件 UBWC、Turnip/ir3 编译器优化、消除后台死循环、合理温控/调度策略），不篡改任何跑分逻辑或系统指标。
> 4. **零专有文件、零个人隐私**：本公开仓库与构建脚本**不包含也不分发**任何 Apple IPSW/macOS 系统文件、高通/小米闭源固件二进制（`*.mbn`、`*.fw` 等）或任何个人账户种子与密钥。所有系统文件由设备或构建机从 Apple 官方渠道获取并在本机组装。

### 本项目由三部分组成

| 层次 | 来源 | 核心内容 |
| --- | --- | --- |
| **一、上游基线** | [`UniXNU/UniXNU`](https://github.com/UniXNU/UniXNU) · [`fangjiejiee/xiaomi-pad-6pro-2-macos`](https://github.com/fangjiejiee/xiaomi-pad-6pro-2-macos) (`0.5.26`) | macOS 27.3 16K 启动链、TurnipMetal Adreno 730 基础驱动、系统设置 60/120/144 Hz、USB 3.0 + 外接显示器 GPU 复制、QcomIris 视频硬解/硬编、Wi-Fi/蓝牙/AWDL、快充、双系统安装器与 `MiPadTools` |
| **二、社区硬件与驱动精华整合** | [`Dimerry/UniXNU-liuqin`](https://github.com/Dimerry/UniXNU-liuqin) (`0.5.27`) · [`yzddmr6/TurnipMetal`](https://github.com/yzddmr6/TurnipMetal) (`1.3.0`) · [`Chengdong-Yu/UniXNU-pong`](https://github.com/Chengdong-Yu/UniXNU-pong) · [`a414339491-source/xiaomi-pad6max-macos`](https://github.com/a414339491-source/xiaomi-pad6max-macos) · [`xin1104/oneplus-pad-pro-macos`](https://github.com/xin1104/oneplus-pad-pro-macos) | 原生 **FPC1264 Touch ID 指纹解锁**、**前后双摄（IMX596 + S5KJN1）+ ISP/CDAF 自动对焦**、**SLPI 自动亮度与四向自动旋转（带息屏降频防耗电）**、**小米灵感触控笔 2 代 + 磁吸充电 HUD**、**麦克风降噪**、**8 GB 低位内存**、**TurnipMetal 1.3.0 编译器/着⾊器/UBWC 自动调优/广色域跳过转换优化**、**AWDL 零拷贝与 `Oerrs` 修复**、**触摸起手提频**、**安装器代理与双渠道更新** |
| **三、本分支原创性能与稳定性工程** | `xiaomi-pad-6pro-macos-turbo` (`0.6.0` – `0.7.5`) | **SM8475 三路 5.5 MiB 系统缓存（2 MiB GPU LLCC + 512 KiB GPU HTW + 3 MiB CPUSS LLCC）真机激活**、**XNU Release 对等热路径（`validation_disables=0x35dec`）、Edge 调度溢出与 Prime Cortex-X2 空转租约修复**、**TurnipMetal `tu_autotune` 硬件 `WFI` 计时/下溢修复与稳态零停顿 `PROFILED` 自动调优 + 全量渲染状态/缓冲绑定去重缓存**、**四档功率/温控引擎（Balanced / Low Power / Performance / Smart Bench 99°C + d1/d2 传感器解耦 + 105/108°C 硬保护）**、**SM8475 真 TSENS 传感器分离**、**修复 `PerfPowerServices` 100% CPU 死循环**、**原生 144 Hz 与 `liuqin-rotated` 兼容修复** |

完整逐文件溯源与许可证清单见 **[CREDITS.md](CREDITS.md)**。

---

## 本分支核心特性

### 1. SM8475 / Adreno 730 底层性能工程
- **真机激活三路 5.5 MiB 系统缓存（LLCC）**（[GpuLlcc.h](package/GpuLlcc.h)）：在放行 SM8475 LLCC PCB 激活寄存器的基础上，实机确认 **SCID 12（2 MiB GPU）+ SCID 11（512 KiB GPUHTW）+ SCID 1（3 MiB CPUSS）** 三路系统缓存全部从 `2 -> 1` 零报错激活（`en=1 gpu=4 htw=3 cpuss=3:2>1 st=2>1/2>1 fail=0`）。
- **XNU Release 对等热路径、Edge 调度与 Cortex-X2 抢占修复**（[BootWatchdogPolicy.c](package/BootWatchdogPolicy.c) · [liuqin-default-spill.patch](patches/xnu-12377/liuqin-default-spill.patch) · [liuqin-prime-x2-rescue.patch](patches/xnu-12377/liuqin-prime-x2-rescue.patch)）：通过 `validation_disables=0x35dec` 关闭开发版内核热路径校验开销（保留串口/崩溃栈/IO 围栏），修复 `sheng_edge_df_may_use_e()` 死代码打通 Default 优先级线程 P→E 溢出，并修复桌面低频 GPU 合成持续续期 `sheng_gpu_render_max_expire` 导致 Cortex-X2 超大核空闲却拒收高优先级 CPU 线程的调度问题（单线程 X2 驻留率 `37.9% → 97.0%`）。
- **TurnipMetal 硬件计时 `PROFILED` 自动调优与平铺/UBWC 优化**：
  - [0040-tu-autotune-Default-to-fast-converging-profiled-mode.patch](userland/metal/mesa/0040-tu-autotune-Default-to-fast-converging-profiled-mode.patch)：将默认渲染路径切换为 `PROFILED` 实测调优，修复 Mesa `emit_metric_timestamp()` 漏发 `tu_cs_emit_wfi()` 导致 SYSMEM 读到 CP 入队时间误杀 GMEM 的底层 Bug，并加入 draw 数量级分桶、单 draw 耗时归一化、无符号概率饱和减法以及收敛后 `1/32` 抽样（稳态零 `WFI`/BO 分配开销），让高过绘纹理混合自动锁定 GMEM（`11.44 GPix/s`）、高顶点几何/粒子自动锁定 SYSMEM（`460 MTris/s` / `416 MPts/s`）。
  - [Texture.mm](userland/metal/driver/Texture.mm)：将 `VK_IMAGE_USAGE_HOST_TRANSFER_BIT` 限制在 `< 256×256` 小纹理，避免 `≥ 256×256` 的共享采样纹理（如 `BGRA8Unorm`）关闭 UBWC 并退化为线性布局，改为 GPU staging 拷贝直接压入 TILE6_3 + UBWC（同时在 Adreno 730 `a7xx_gen1` 上严格保留 `MTLTextureUsagePixelFormatView` 视图一致性，`0031` 仅对 `ubwc_all_formats_compatible` 架构生效）。
- **TurnipMetal 1.3.0 编译器与渲染热路径优化**（精选移植自 [`yzddmr6/TurnipMetal`](https://github.com/yzddmr6/TurnipMetal)，保持 `liuqin` 外接屏内核 ABI 完全兼容）：
  - 参数缓冲区句柄提升至 shader preamble（`0032`，`-6.3% (sy)` 等待周期）
  - 次级命令缓冲 LRZ 写保护修复（`0033`）
  - Turnip autotune UBWC fast-clear 带宽折减（`0034`，UBWC clear+store 场景大幅提速）
  - 独立纹理采样合批与发散分支守卫（`0035`）
  - `ir3/merge_regs` 寄存器合并编译提速（`0036`）
  - 整块覆盖的广色域 Surface 跳过冗余前置转换（`RenderPass.mm` / `Texture.h`，Flutter 等广色域应用单帧 GPU 耗时显著降低）
  - 常量通道 `simd_shuffle` 降级为单条 `nir_read_invocation` 指令（`compiler/builtins.cpp`）
- **四档性能与温控管理**（[HeatLimit.h](package/HeatLimit.h) · [ShengPowerPolicy.h](package/ShengPowerPolicy.h) · `MiPadTools`）：
  - `kern.unixnu_power_mode=0`（均衡：CPU 92°C / GPU 85°C）
  - `kern.unixnu_power_mode=1`（低功耗省电）
  - `kern.unixnu_power_mode=2`（高性能：CPU 94°C / GPU 90°C + DDR 3196 MHz + d1/d2 解耦）
  - `kern.unixnu_power_mode=3`（Smart Bench 跑分模式：CPU/GPU 99°C 上限 + GPU 智能瞬时满频 900 MHz，保留 `105°C` 强制降频与 `108°C` 硬件安全熔断）
- **全局虚拟化状态隐藏且无后台偷核**（[BootWatchdogPolicy.c](package/BootWatchdogPolicy.c)）：`vmm-hide=*,!WindowServer,!watchdogd,!amfid,!PerfPowerServices`，既保持物理 Mac 路径（Apple ID / AirPlay / Weather / VFX Metal Tier-2），又避免 `PerfPowerServices` 死循环枚举 Apple SMC 键吃满单核。

### 2. 社区全套硬件适配（来自 `Dimerry/UniXNU-liuqin` 等）
- **Touch ID 原生指纹解锁**：侧边 FPC1264 指纹传感器，接入 macOS 系统设置指纹录入与锁屏解锁（`sheng-biometricd` + `AppleKeyStore` BioUnlock），内核直接只读使用平板原有 `modem:fpcliu` 固件。
- **前后双摄像头 + ISP 调优**：前置 IMX596 + 后置 S5KJN1（Virtual UVC 1.1），支持 CDAF 自动对焦、AE/AWB/LSC 与 `LiuqinCamera` 调优工具。
- **SLPI 环境光与重力传感器**：支持连续自动亮度与四向自动旋转（已修复 `liuqin-rotated` 避免将系统设置的 `144 Hz` 回退到 `120 Hz`，并合入参考自 `xin1104/oneplus-pad-pro-macos` 的息屏 0.5 Hz 低频休眠退避）。
- **小米灵感触控笔 2 代**：支持 4096 级压感、倾斜、悬停、按键、16 ms 平滑拖拽与磁吸充电悬浮窗（`liuqin-pen-hud`）。
- **麦克风降噪 + 触摸起手提频 + AWDL 零拷贝/抗误报 `Oerrs`**：全面提升日常流畅度、通话与隔空投送稳定性。

---

## 支持状态

✅ 本分支实机验证　🟡 上游/社区已验证（待本分支联合回归）　❌ 暂不支持

> 本分支实机测试平台：**小米平板 6 Pro 12 GB + 512 GB 天马屏 (`m81_36_02_0a`)**。社区适配涵盖 12 GB（华星/天马）、8 GB（含低位内存实验，天马/华星）及 16 GB 配置。

| 状态 | 模块 | 说明 |
| :---: | --- | --- |
| ✅ | 系统与存储 | macOS 27.3（`26C5035r`，arm64e 16K），内置 UFS 独立分区持久存储，支持 Mac & Android 双系统或单系统 |
| ✅ | CPU / 内存 / 温控 | SM8475 八核全开，12 GB 可用 10.98 GiB；SM8475 真 TSENS 分离；4 档功率/温控策略 + 105/108°C 熔断 |
| ✅ | GPU 与显示 | Adreno 730 `TurnipMetal` + 2 MiB GPU LLCC + 硬件 UBWC + TurnipMetal 1.3.0 编译器优化；系统设置原生 60 / 120 / 144 Hz |
| ✅ | 触控 / 屏幕键盘 / 键盘盖 | 多点触控、弹出式虚拟键盘、官方键盘保护套（按键 + 三指触控板） |
| ✅ | Wi-Fi / 蓝牙 / AWDL | WCN6855 2.4/5 GHz Wi-Fi、蓝牙、隔空投送（含零拷贝与 `Oerrs` 分类修复） |
| ✅ | 充电与快充 | 电池电量/整机功耗遥测、小米/PD PPS 快充（45°C 温控降流；可 `sudo sysctl kern.fastcharge=0` 关闭） |
| ✅ | 视频硬解/硬编 & USB 3.0 | QcomIris H.264/HEVC 硬解硬编、USB 3.0（5 Gbps）扩展坞、外接显示器 GPU 复制 |
| ✅ | MiPadTools 状态栏 | 实时频率/温度/功耗监控、性能模式三档切换、自动旋转/自动亮度开关、一键进更新或 Fastboot |
| ✅ | Touch ID（FPC1264） | 继承自 [`Dimerry/UniXNU-liuqin`](https://github.com/Dimerry/UniXNU-liuqin)，`0.7.0` 实机已点亮（`stage=4 / powered=1 / qsee=7 / err=0`，`biometrickitd` 运行正常） |
| ✅ | 双摄（IMX596 + S5KJN1） | 继承自 [`Dimerry/UniXNU-liuqin`](https://github.com/Dimerry/UniXNU-liuqin)，`0.7.0` 实机前后双摄 UVC 设备均已枚举，`LiuqinCamera.app` 与 9 项 ISP 调优就绪 |
| ✅ | 自动亮度 / 自动旋转 / 触控笔 2 代 | 继承自 [`Dimerry/UniXNU-liuqin`](https://github.com/Dimerry/UniXNU-liuqin)，`0.7.0` 实机 `LiuqinPenService` 与 `liuqin-rotated`（保 144 Hz + 息屏 0.5 Hz 退避）均已在线 |
| 🟡 | 扬声器与麦克风 | 有声音且含麦克风降噪；**无扬声器物理保护，请勿长时间最大音量外放** |
| 🟡 | 睡眠与唤醒 | 电源键/合盖睡眠与唤醒可用；待机仍耗电，过夜建议插电或关机 |
| ❌ | Apple 系统 OTA / FileVault / 定位 / AV1 硬解 | 请关闭 macOS 自动系统更新 |

---

## 实机跑分演进（UniXNU Bench v2.8）

所有跑分均在真机（小米平板 6 Pro 12 GB + 512 GB 天马屏）实测、公开可验证：

| 版本 | 关键变化 | 综合分 | CPU 单核 | CPU 多核 | 内存 | GPU |
| --- | --- | :---: | :---: | :---: | :---: | :---: |
| 基线 (`0.4.10`) | 早期版本基线 | ~6,500 | — | — | — | — |
| `0.5.0-turbo` | 初期性能模式与调度调优 | 8,183 | 2,072 | 5,180 | 3,408 | 56,290 |
| `0.6.0-turbo` | 上游 `0.5.26` + 4 档温控 + `vmm-hide=*` + 144 Hz | 11,393 | 3,392 | 8,019 | 4,284 | 64,831 |
| `0.6.1-turbo` | **2 MiB GPU LLCC + 512 KiB HTW 真机激活**（注：含 `sched_profile=2` 与 `PerfPowerServices` 已知问题） | 11,220 | 3,118 | **8,161** | 4,112 | **66,263** |
| `0.6.2-turbo` | 修复 `PerfPowerServices` 100% 死循环 + Mode 3 99°C + Adreno 730 硬件 UBWC 解锁（`therm_cap=0`） | **11,539** | **3,444** | 7,942 | **4,358** | **66,844** |
| `0.7.0` | 合入 Dimerry `0.5.27` 全套硬件 + TurnipMetal `1.3.0` 编译器/纹理合批/UBWC 自动调优优化（`gpu_texture_fill` 翻倍至 `10.16`） | **12,040** | 3,399 | 7,763 | 4,246 | **80,707** |
| `0.7.1` | 三路 5.5 MiB LLCC（首次激活 3 MiB CPUSS SCID 1）+ XNU Release 对等热路径 `0x35dec` + Edge 溢出修复 + TurnipMetal `Draws.mm` 状态去重缓存 + `Metal3` + Mesa `0037`–`0039` | 12,472 | 3,459 | 8,170 | 4,490 | 82,657 |
| `0.7.2` – `0.7.3` | `liuqin-prime-x2-rescue.patch`（X2 驻留 `37.9% → 97.0%`）+ Turnip `PROFILED` 自动调优初版（`geometry_tris` 暴涨 `+70.6%`） | 12,908 | **3,493** | 8,153 | **4,536** | 91,664 |
| **`0.7.5`** | **修复 Turnip `tu_autotune` `WFI` 硬件计时 Bug + `uint32_t` 下溢 Bug + draw 分桶与稳态零停顿 `1/32` 抽样（GMEM/SYSMEM 双路径全面拉满）** | **13,400** | 3,481 | **8,642** | 4,475 | **98,905** |

---

## 安装与更新

详细步骤、分区说明和排障请阅读 **[docs/INSTALL.md](docs/INSTALL.md)**；自行编译请阅读 **[docs/BUILD.md](docs/BUILD.md)**。

### 快速步骤
1. 平板已解锁 Bootloader，备份全部数据（首次安装会清空数据，更新保留全部数据）。
2. 平板关机后按住 **音量下 + 电源键** 进入 fastboot，连接电脑后运行（仅内存启动，不改写分区）：
   ```sh
   fastboot boot installer.img
   ```
3. 在平板安装界面选择：
   - **首次安装**：点「安装 macOS」，选择安卓保留空间（0 GB 为单系统，16 GB 及以上为双系统）、语言地区与账户，连 Wi-Fi（支持填 HTTP 代理）后自动下载安装。
   - **无损更新**：点「更新 macOS」，保留全部 macOS 应用、文件、设置及安卓分区。

---

## 关于 Mac & Android 双系统

- 安装时可自由滑动调整安卓保留空间；设为 `0 GB` 即纯 macOS 单系统。
- 开机选择页支持触控或按键：**音量上**进 macOS、**音量下**进 Android、**电源键**进「安装与更新」。
- 首次进入 Android 需在小米 Recovery 中选择「清除数据」（仅格式化安卓区，不影响 macOS）。
- 使用双系统时请勿接受 Android OTA 系统更新，以免覆盖启动槽位。

---

## 许可与免责声明

- 项目主体采用 **BSD-2-Clause-Patent**（见 [LICENSE](LICENSE)）；`drivers/`、`firmware/`、`hal/`、`userland/`、`userland/metal/mesa/` 等目录内组件保留各自的原始许可证（包括 BSD-2-Clause-Patent、MIT、GPL-2.0-only 等），详情见 **[CREDITS.md](CREDITS.md)**。
- 本仓库与 Apple Inc.、小米集团、Qualcomm 无任何隶属或授权关系。
- 刷机与运行第三方内核存在数据丢失及硬件风险，请自行备份并评估风险；**无扬声器物理保护，请勿长时间满音量播放；Mode 3 跑分模式仅建议短时散热良好环境下使用**。
