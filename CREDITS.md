<!-- SPDX-License-Identifier: BSD-2-Clause-Patent -->
# 来源说明与完整致谢（Credits & Attribution）

本项目 `xiaomi-pad-6pro-macos-turbo` 是建立在整个 UniXNU 与开源主线 Linux / Mesa 社区长期积累之上的社区整合分支。为了保持绝对透明、尊重每一位开发者的原创劳动、并避免任何社区误解，本文档逐项列明所有上游基线、合入/参考的开源仓库、对应模块及原始许可证。

> 如果本清单存在任何署名遗漏、链接失效、来源标注偏差或授权合规疑问，请直接提交 GitHub Issue，我们会第一时间核查、补充或按原作者意愿处理。

---

## 一、核心上游基线

| 项目 | 作者 / 组织 | 许可证 | 在本项目中的角色 |
| --- | --- | --- | --- |
| [`UniXNU/UniXNU`](https://github.com/UniXNU/UniXNU) | UniXNU contributors | BSD-2-Clause-Patent | macOS 27.3 16K 核心内核补丁、设备树构建与打包工具链 |
| [`fangjiejiee/xiaomi-pad-6pro-2-macos`](https://github.com/fangjiejiee/xiaomi-pad-6pro-2-macos) | @fangjiejiee 及社区贡献者 | BSD-2-Clause-Patent | **本仓库直接上游基线（基于 `0.5.26` / `521019d`）**：liuqin macOS 启动链、144 Hz 显示、USB 3.0、QcomIris 视频硬解/硬编、外接屏 GPU 复制、Wi-Fi/蓝牙/AWDL、快充、安装器、MiPadTools 基础框架 |
| [`UniXNU/uefi-sheng`](https://github.com/UniXNU/uefi-sheng) · [`Project-Silicium/Mu-Silicium`](https://github.com/Project-Silicium/Mu-Silicium) · [`tianocore/edk2`](https://github.com/tianocore/edk2) | UniXNU / Silicium / TianoCore | BSD-2-Clause-Patent | UEFI 引导固件与内存布局 |
| [`UniXNU/UniXNU-sheng`](https://github.com/UniXNU/UniXNU-sheng) | UniXNU contributors | BSD-2-Clause-Patent | 小米平板 6S Pro 驱动架构（音频、电池、Wi-Fi、显示等诸多模块源自此项目） |

---

## 二、本分支整合的社区硬件适配与优化

### 1. [`Dimerry/UniXNU-liuqin`](https://github.com/Dimerry/UniXNU-liuqin) (`0.5.27`, commit `a1c64ab`)
- **许可证**：BSD-2-Clause-Patent（`drivers/QcomCamera/` 保留其目录内 `LICENSE`）
- **整合内容**：
  - **原生 Touch ID 指纹解锁（FPC1264）**：`drivers/NativeTouchID/`、`package/FingerprintProbe.cpp`、`package/KeyStoreProbe.cpp`、`patches/applekeystorestate/0002-bio-unlock.patch`、`patches/unixnu/0012-macos-touchid-addon.patch`、`patches/unixnu/0013-loginwindow-cache-seed.patch`、`scripts/build-fingerprint-app.py`、`scripts/stage-fingerprint-firmware.py` 及全部指纹单测。
  - **前后双摄像头（IMX596 + S5KJN1）与 ISP/CDAF 调优**：`drivers/QcomCamera/`、`package/LiuqinCameraProbe.cpp`、`package/ShengVirtualUvc.cpp`、`package/YudiCamIsp.c`、`package/YudiCamSensorTables.h`、`scripts/build-qcom-camera.py`、`scripts/build-sheng-uvc.py`、`userland/camera/`。
  - **SLPI 传感器、自动亮度与四向自动旋转**：`package/SlpiProbe.cpp`、`package/SlpiStd.h`、`package/AppleARMBacklight.cpp`、`scripts/pack-liuqin-sensors.py`、`userland/rotate/liuqin-rotated.m`。
  - **小米灵感触控笔 2 代与磁吸充电悬浮窗**：`package/LiuqinPenService.cpp`、`package/LiuqinPenTracker.h`、`package/PenChargeDecode.h`、`userland/penhud/liuqin-pen-hud.m`。
  - **音频麦克风降噪**：`hal/mic_ns.h`、`hal/ShengAudioPlugIn.c`。
  - **电源、GPU 与系统细节增强**：`drivers/LiuqinAdreno/GpuLevelPolicy.h`（`lq_touch_start` 触摸起手 815 MHz 提频）、`drivers/LiuqinGpu/LiuqinGpuHang.h`（`liuqinPairAfterSleep` 休眠后时钟校准）、`status/0008-liuqin-power-telemetry.patch`、`variants/8gb/MemoryMapLib.c`（8 GB 低位内存）、`installer/tablet/setup.py`（HTTP 代理提示、MB 体积显示、双渠道更新框架、单系统 `charger_only` 修复）、`scripts/archive-prev-log.sh`。

### 2. [`yzddmr6/TurnipMetal`](https://github.com/yzddmr6/TurnipMetal) (`1.3.0`) & [`yzddmr6/onepluspad-2pro-macos`](https://github.com/yzddmr6/onepluspad-2pro-macos)
- **许可证**：BSD-2-Clause-Patent（`userland/metal/mesa/*.patch` 为 MIT，保留对应 `.license` 文件）
- **作者与贡献者**：@yzddmr6、@wuyi-levard、@stmtc233、@erhai、@cyq1017、@chentairan 等
- **整合内容**（保持与 `liuqin` 外接屏内核 ABI 完全兼容）：
  - `userland/metal/driver/RenderPass.mm` & `Texture.h`（commit `bf6670d`）：整块覆盖的广色域 Surface 跳过冗余前置转换。
  - `userland/metal/compiler/builtins.cpp`（commit `0488ca1`）：常量通道 `simd_shuffle` 编译为单条 `nir_read_invocation`。
  - `userland/metal/mesa/0032-ir3-Hoist-global-loads-that-ldg.k-does-not-take.patch`（源 `0027`）：参数缓冲区句柄提升至 shader preamble。
  - `userland/metal/mesa/0033-tu-Keep-the-LRZ-writes-in-front-of-a-secondary-s-own.patch`（源 `0044`）：修复次级命令缓冲中的 LRZ 写保护。
  - `userland/metal/mesa/0034-tu-autotune-Do-not-charge-pixel-bandwidth-for-UBWC-c.patch`（源 `0068`，@wuyi-levard）：Turnip autotune 折减 UBWC fast-clear 像素带宽。
  - `userland/metal/mesa/0035-ir3-Batch-independent-texture-fetches-and-guard-if-c.patch`（源 `0069`，@stmtc233）：片元着色器独立纹理采样合批与发散分支守卫。
  - `userland/metal/mesa/0036-ir3-merge_regs-Do-not-go-through-a-whole-set-for-eac.patch`（源 `0070`）：`ir3/merge_regs` 编译加速。
  - `userland/metal/driver/Capabilities.mm`（commit `3e150ba`）：补全 `MTLGPUFamilyMetal3` 与 `MacCatalyst1/2` 能力声明（保留 `WindowServer <= Apple3` 避免慢速模糊）。
  - `userland/metal/mesa/0037-tu-Skip-the-copy-for-empty-shader-binaries.patch`（源 `0057`，@John962-65）：跳过空着色器二进制的 `memcpy`。
  - `userland/metal/mesa/0038-nir-search-Keep-the-known-low-zero-bits-when-an-inst.patch`（源 `0060`，@wuyi-levard）：`nir_opt_algebraic` 保留已知低位零分析结果大幅提速编译。
  - `userland/metal/mesa/0039-nir-range_analysis-Stop-at-phis-whose-result-is-know.patch`（源 `0061`，@wuyi-levard）：`nir_range_analysis` 复用已知 phi 结果提速并收紧范围分析。
  - 以及随上游 `0.5.26` 继承的 TurnipMetal 主体驱动、弹出式虚拟键盘与 [`yzddmr6/ErhaiStatus`](https://github.com/yzddmr6/ErhaiStatus)（`MiPadTools` 基础）。

### 3. [`Chengdong-Yu/UniXNU-pong`](https://github.com/Chengdong-Yu/UniXNU-pong)
- **许可证**：BSD-2-Clause-Patent
- **参考与整合内容**：
  - `patches/xnu-12377/liuqin-macos-vmm-hide-wildcard.patch`：`vmm-hide` 通配符与反选语法（`*,!WindowServer,!watchdogd,!amfid,!PerfPowerServices`）。
  - SM8475 平台硬件寄存器与 Adreno 730 底层参考资料。

### 4. [`a414339491-source/xiaomi-pad6max-macos`](https://github.com/a414339491-source/xiaomi-pad6max-macos)
- **许可证**：MIT
- **整合内容**（commit `b6429c3`）：
  - `package/WifiAwdlCore.h`（`sheng_awdl_classify_tx_rc`）：区分 AWDL 瞬时流控反压（`-ENOBUFS` / `-ENETDOWN`）与真正硬件错误，避免 `awdl0 Oerrs` 虚高触发 AirDrop 断流。
  - `package/WifiAwdl.cpp`（`awdlOutput`）：单段连续 `mbuf` 零拷贝直发快路径。

### 5. [`xin1104/oneplus-pad-pro-macos`](https://github.com/xin1104/oneplus-pad-pro-macos)
- **许可证**：BSD-2-Clause-Patent
- **参考与整合内容**（PR #72 / commit `7056cfb`）：
  - `userland/rotate/liuqin-rotated.m`：屏幕休眠时将旋转检测定时器从 `250 ms`（4 Hz）自动退避至 `2000 ms`（0.5 Hz），唤醒后立即恢复，降低待机唤醒耗电。

### 6. 本分支原创优化（`xiaomi-pad-6pro-macos-turbo`）
- `package/GpuLlcc.h`、`drivers/LiuqinAdreno/PongAdrenoPlatform.cpp` & `package/BootDiagExport.c`：SM8475 2 MiB GPU LLCC（SCID 12）+ 512 KiB GPU HTW（SCID 11）+ 3 MiB CPUSS 系统缓存（SCID 1，`sm8450_data`）激活与遥测。
- `userland/metal/mesa/0031-tu-Keep-UBWC-for-mutable-images-on-ubwc_all_formats_compatible.patch` & `userland/metal/driver/Texture.mm`：限制 `VK_IMAGE_USAGE_HOST_TRANSFER_BIT` 于 `< 256×256` 小纹理以保障大尺寸共享采样纹理走 GPU staging 压入 TILE6_3 + UBWC（`0031` 仅作用于支持 `ubwc_all_formats_compatible` 的架构，在 Adreno 730 `a7xx_gen1` 上保持完整 `MTLTextureUsagePixelFormatView` 视图一致性）。
- `userland/metal/mesa/0040-tu-autotune-Default-to-fast-converging-profiled-mode.patch`（受 UniXNU NativeAdrenoMetal M5.0 启用 `TU_AUTOTUNE_ALGO=profiled` 思路启发）：修复 Mesa Turnip `emit_metric_timestamp()` 漏发 `tu_cs_emit_wfi()` 导致 SYSMEM 读到前端入队耗时的问题及概率向下步进 `uint32_t` 下溢问题，引入 `rp_key` draw 数量级分桶、单 draw 归一化、确定性 1+1 首探及收敛后 `1/32` 零停顿抽样。
- `patches/xnu-12377/liuqin-prime-x2-rescue.patch`：修复桌面低频 GPU 合成持续续期 `sheng_gpu_render_max_expire` 租约导致空闲 Cortex-X2 超大核被隔离、拒收高优先级 CPU 线程的调度问题。
- `package/HeatLimit.h`、`package/ShengPowerPolicy.h`、`package/ThermalProbe.cpp`、`package/ThermalMap.h`、`package/LiuqinStatus.cpp`：4 档实机功率/温控策略（含 d1/d2 解耦、Smart Bench 99°C + 105/108°C 熔断）、SM8475 真 TSENS 传感器映射与 `MiPadTools` 性能模式切换。
- `package/BootWatchdogPolicy.c`：定位并修复 `vmm-hide=*` 下 `PerfPowerServices`（`PLSMCMetricsAgent getAllKeys`）100% CPU 死循环；启用 Release 对等 `validation_disables=0x35dec` 消除开发版内核热路径校验开销（保留串口/崩溃栈/IO 围栏）。
- `patches/xnu-12377/liuqin-default-spill.patch`：修复 `sheng_edge_df_may_use_e()` 误判 `role == 0u` 导致 Default 优先级线程永不溢出至 A510 小核的死代码 Bug。
- `userland/metal/driver/Draws.h` & `Draws.mm`：动态渲染状态、视口/裁剪框与顶点/索引缓冲绑定去重缓存（配合对象保活与 ICB 失效保护），降低高 Draw Call 几何吞吐开销。
- `userland/rotate/liuqin-rotated.m`：兼容系统设置原生 `144 Hz`，防止登录与唤醒时误将 144 Hz 降回 120 Hz。

---

## 三、更多上游与开源依赖

- **同机型历史贡献者**：[`jcs66/UniXNU-liuqin-ipados27`](https://github.com/jcs66/UniXNU-liuqin-ipados27)、[`1696108518/UniXNU-liuqin-ipados27`](https://github.com/1696108518/UniXNU-liuqin-ipados27)、[`verssionhack/unixnu-liuqin`](https://github.com/verssionhack/unixnu-liuqin)、@ClozyA、@qyxxw998、@Cocoeasy、@cheems886
- **其他 UniXNU 参考**：[`Droid-VM/UniXNU`](https://github.com/Droid-VM-UniXNU/UniXNU)、[`Thxsry/unixnu-elden`](https://github.com/Thxsry/unixnu-elden)、[`lenzhang/UniXNU-xiaomipad8pro`](https://github.com/lenzhang/UniXNU-xiaomipad8pro)
- **底层驱动与工具链**：[Mesa (Turnip / Freedreno)](https://gitlab.freedesktop.org/mesa/mesa)、[LLVM](https://github.com/llvm/llvm-project)、[Linux Kernel (`ath11k` / `qcom`)](https://github.com/torvalds/linux)、[ShengUfs](https://github.com/UniXNU/ShengUfs)、[QcomDwc3](https://github.com/UniXNU/QcomDwc3)、[ShengHidInput](https://github.com/UniXNU/ShengHidInput)、[ShengNovatekTouch](https://github.com/UniXNU/ShengNovatekTouch)、[QcaBluetooth](https://github.com/UniXNU/QcaBluetooth)、[SoftwareAES](https://github.com/UniXNU/SoftwareAES)、[linux-apfs-rw](https://github.com/linux-apfs/linux-apfs-rw)、[lvgl](https://github.com/lvgl/lvgl)、[blacktop/ipsw](https://github.com/blacktop/ipsw)
