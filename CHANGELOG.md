<!-- SPDX-License-Identifier: BSD-2-Clause-Patent -->
# 更新记录（Changelog）

## 0.7.0（社区全功能整合与开源版，2027-01-02）

### 社区硬件适配整合
- 合入 [`Dimerry/UniXNU-liuqin`](https://github.com/Dimerry/UniXNU-liuqin) (`0.5.27`) 全套 `liuqin` 硬件功能：
  - 原生 **FPC1264 Touch ID**（系统设置录入 + 锁屏指纹解锁，直接只读平板原有 `modem:fpcliu`）
  - 前置 **IMX596** + 后置 **S5KJN1** 双摄像头（Virtual UVC 1.1 + CDAF 自动对焦 + ISP AE/AWB/LSC + `LiuqinCamera` 调优工具）
  - **SLPI** 环境光传感器（连续自动亮度）与重力传感器（四向自动旋转 `liuqin-rotated`）
  - **小米灵感触控笔 2 代**（4096 级压感、倾斜、悬停、按键、16 ms 平滑拖拽）与磁吸充电悬浮窗（`liuqin-pen-hud`）
  - 麦克风降噪（`hal/mic_ns.h`）、8 GB 低位内存（+1,055 MiB）、触摸起手 GPU 815 MHz 提频（`lq_touch_start`）、休眠后 GPU/CPU 时钟重校准（`liuqinPairAfterSleep`）、`MiPadTools` 功耗遥测与自动旋转/自动亮度开关、安装器 HTTP 代理与双渠道更新。
- 修正 `liuqin-rotated` 以完全尊重系统设置原生 `60 / 120 / 144 Hz`（避免登录与唤醒时把 144 Hz 回退到 120 Hz），并参考 [`xin1104/oneplus-pad-pro-macos`](https://github.com/xin1104/oneplus-pad-pro-macos) PR #72 加入息屏 0.5 Hz 定时器退避。
- 合入 [`a414339491-source/xiaomi-pad6max-macos`](https://github.com/a414339491-source/xiaomi-pad6max-macos)（MIT）的 AWDL 单 `mbuf` 零拷贝快路径与 `sheng_awdl_classify_tx_rc`（避免流控反压误记 `awdl0 Oerrs`）。

### TurnipMetal 1.3.0 图形与编译器优化整合
- 从 [`yzddmr6/TurnipMetal`](https://github.com/yzddmr6/TurnipMetal) (`1.3.0`) 精选合入零 ABI 破坏的核心优化：
  - 整块覆盖广色域 Surface 跳过冗余前置转换（`bf6670d`）
  - 常量通道 `simd_shuffle` 降级为单条 `nir_read_invocation` 指令（`0488ca1`）
  - Mesa/ir3 补丁 `0032`–`0036`：参数缓冲区句柄提升至 preamble、次级命令缓冲 LRZ 写保护修复、Turnip autotune UBWC fast-clear 带宽折减、独立纹理采样合批与发散 if 链守卫、`ir3/merge_regs` 编译加速。

### 文档与开源合规
- 重写 [README.md](README.md) 并新增 [CREDITS.md](CREDITS.md)，完整透明标注所有上游与社区项目来源、对应文件与原许可证，移除上游个人赞赏二维码，确认零专有固件与零个人数据残留。
- **实机验证（12 GB + 512 GB 天马屏，UniXNU Bench v2.8）**：综合突破 **`12,040`**（单核 `3,399` / 多核 `7,763` / 内存 `4,246` / **GPU `80,707`**，较 `0.6.2` GPU 暴涨 **+20.7%**；`gpu_texture_fill` `5.02 → 10.16` 翻倍、`gpu_geometry_tris` `+31.1%`、`gpu_bloom_postfx` `+25.6%`）；Touch ID（FPC1264）、前后双摄、触控笔 2 代服务、`liuqin-rotated` 全部真机点亮，`PerfPowerServices` `0.0%` CPU、`therm_cap=0`。

---

## 0.6.2（2027-01-02）

- **修复 `PerfPowerServices` 100.8% CPU 死循环**：在 `BootWatchdogPolicy.c` 将 `vmm-hide` 调整为 `*,!WindowServer,!watchdogd,!amfid,!PerfPowerServices`，消除开机后持续偷核与 15–20°C 待机预热。
- **Mode 3 跑分模式温控优化**：仅将 `HEAT_CPU_BENCH_MC` / `HEAT_GPU_BENCH_MC` 提高至 `99°C`（解决 GPU 94°C 过早限频问题；Mode 0/1/2 及 `105/108°C` 硬保护不变）。
- **解锁 Adreno 730 硬件 UBWC（WebGL2 / Metal）**：
  - 新增 `0031-tu-Keep-UBWC-for-mutable-images-on-ubwc_all_formats_compatible.patch`，在 Adreno 730 硬件 `MUTABLEEN` 支持下为 `MTLTextureUsagePixelFormatView` 常规色表保留 UBWC。
  - 在 `Texture.mm` 将 `VK_IMAGE_USAGE_HOST_TRANSFER_BIT` 限于 `< 256×256` 小纹理，使大尺寸共享采样纹理通过 GPU staging 拷贝获得宏块平铺与 UBWC 压缩。

- **实机验证（UniXNU Bench v2.8）**：综合 **`11,539`**（单核 **`3,444`** / 多核 `7,942` / 内存 **`4,358`** / GPU **`66,844`**），`PerfPowerServices` 降至 `0.1%` CPU，GPU 全程 `therm_cap=0` 零温控降频。

## 0.6.1（2027-01-01）

- **真机激活 SM8475 2 MiB GPU LLCC + 512 KiB GPU HTW**：在 `package/GpuLlcc.h` 放行 `SHENG_LLCC_REG_PCB_ACT`，实机确认 `[gpu llcc] en=1 gpu=4 htw=3 st=2>1/2>1 fail=0:0x0:0x0`。
- UniXNU Bench v2.8 实测：多核 `8,161`（新纪录）、GPU `66,263`（TurnipMetal 榜单第一）。

## 0.6.0（2027-01-01）

- 基于 `fangjiejiee/xiaomi-pad-6pro-2-macos` `0.5.26` 重建，集成 4 档功率/温控策略（`kern.unixnu_power_mode=0..3`）、SM8475 真 TSENS 传感器分离、`vmm-hide=*`、系统设置原生 60/120/144 Hz 与新版 `MiPadTools`。
- UniXNU Bench v2.8 实测综合 `11,393`（单核 `3,392` / 多核 `8,019` / 内存 `4,284` / GPU `64,831`）。
