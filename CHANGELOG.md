<!-- SPDX-License-Identifier: BSD-2-Clause-Patent -->
# 更新记录（Changelog）

## 0.7.5（Turnip `PROFILED` 硬件计时修复与 Cortex-X2 调度完整版，2027-01-02）

> 合并了 `0.7.2`–`0.7.5` 连续实机迭代的全部底层修复，均为 100% 正规内核与图形驱动工程（零跑分特判、保持完整 Metal 视图一致性与 `105/108°C` 温控硬保护）。

- **修复 Turnip `tu_autotune` `PROFILED` 模式两大底层 Bug 并启用稳态零停顿调优（`userland/metal/mesa/0040-tu-autotune-Default-to-fast-converging-profiled-mode.patch`）**：
  - **补齐 GPU 时间戳 `WFI` 同步**：修复 Mesa Turnip `emit_metric_timestamp()` 直接执行 `CP_REG_TO_MEM(CP_ALWAYS_ON_COUNTER)` 漏发 `tu_cs_emit_wfi()` 的 Bug（与 `tu_query_pool.cc:vkCmdWriteTimestamp2` 对齐），根除 SYSMEM 通道因缺少每 tile Resolve 同步仅测到 CP 前端入队耗时（`~0.5 ms`）而系统性错杀 GMEM 的问题，并补全时间戳差值下溢防护。
  - **修复概率步进 `uint32_t` 无符号下溢**：将向下收敛步进改为饱和减法，避免 `5u - 10u` 下溢成 `4,294,967,291` 导致所有 GMEM 占优场景永久错锁 SYSMEM。
  - **粗粒度 draw 数量级分桶与单 draw 归一化**：在 `rp_key` 加入 `util_logbase2(drawcall_count) >> 1` 分桶，并按 `MAX2(entry.draw_count, 1u)` 归一化 GPU 耗时，防止小批预热 pass 污染大批量高过绘 pass。
  - **确定性 1+1 首探 + 稳态零 `WFI` 抽样**：采用 `MIN_PROFILE_DURATION_COUNT=1`、`100/0` 确定性探测与 `85/15` 快速收敛；收敛至稳态后自动降频为 `1/32` 抽样（锁定后 `0` 抽样），未抽样帧跳过 `rp_entry` 挂载，彻底消除稳态 `WFI` 停顿与 autotune BO 分配开销。
- **修复 Prime Cortex-X2 超大核空闲租约滞留（`patches/xnu-12377/liuqin-prime-x2-rescue.patch`）**：桌面低频 UI 合成持续刷新 `250 ms` 的 `sheng_gpu_render_max_expire` 租约导致 `sheng_prime_reserved_for_render()` 长期返回真、即便 CPU 7 处于空闲也拒收普通高优先级 CPU 线程。修复后单线程 X2 驻留率从 `37.9%` 提升至 **`97.0%`**（`1T-USER_INTERACTIVE`）与 `24.5% → 71.0%`（`1T-DEFAULT`），多核冷态调度吞吐全面提升。
- **实机验证（12 GB + 512 GB 天马屏，UniXNU Bench v2.8，Mode 3 / `sched_profile=1` / 60 Hz）**：
  - 综合分暴涨至 **`13,400`**（较 `0.7.1` 的 `12,472` 大涨 **`+928` 分**），**GPU 飙升至 `98,905`**（较 `0.7.1` 暴涨 **`+16,248` 分 / `+19.7%`**），**CPU 多核冲上 `8,642`**（`+472` 分），单核 `3,481`，内存 `4,475`。
  - GPU 全 6 项同步破纪录：`gpu_texture_fill 11.438 GPix/s`、`gpu_bloom_postfx 2,548.7 FPS`、`gpu_raymarch_3d 4,452.0 FPS`、`gpu_shader_fp32 355.4 GFLOPS`、`gpu_geometry_tris 460.1 MTris/s`、`gpu_particle_sph 416.0 MPts/s`。
  - 三路 5.5 MiB LLCC（`fail=0`）、Touch ID、前后双摄（`stage=11`）、触控笔 2 代、144 Hz 与 `liuqin-rotated` 全部通过验证。

---

## 0.7.1（内核热路径与 TurnipMetal 性能强化版，2027-01-02）

- **XNU Release 对等热路径（`package/BootWatchdogPolicy.c`）**：将 `validation_disables` 从 `0x11040` 提升至 `0x35dec`，通过 XNU 原生 `KF_*_OVRD` 静态键关闭开发版内核的 `mach_assert`/`lck_rw_debug`、`pmap` PV 列表校验、`procref` 系统调用追踪、`comprsv`/`matv`/`traptrace`/`iotrace`/`sched_debug_pmc` 等热路径校验开销，同时完整保留串口日志（`0x2`）、栈快照（`0x10`）与 IO 超时围栏（`0x8000`）。
- **修复 Edge 调度器 Default 溢出死代码（`patches/xnu-12377/liuqin-default-spill.patch`）**：将 `sheng_edge_df_may_use_e()` 中永远为假的 `role == 0u` 修正为 `role < 2u`（因 `base_pri >= BASEPRI_DEFAULT` 恒返回 `1u`），在保护 UI 关键线程与 GPU 渲染线程留在 P 核的前提下真正打通 Default 优先级线程的 P → E 溢出与小核窃取。
- **激活 SM8475 3 MiB CPUSS 系统缓存（`package/GpuLlcc.h`、`package/BootDiagExport.c`）**：按主线 Linux `sm8450_data`（`SCID 1`, `3072 KiB`, `retain_on_pc=true`, `activate_on_init=true`）检查并激活 CPU 系统缓存切片（保留 XBL 既有 SCT 配置），并在 `[gpu llcc]` 遥测新增 `cpuss=<stage>:<before>><after>` 状态输出。
- **Smart Bench 单核 X2 电压裕量调优（`package/CpuFreqProbe.cpp`）**：Mode 3 下维持 X2 超大核 8% 即刻顶频，并将 A710/A510 顶频阈值调至 35%/45%，避免单核测试时轻微后台/触摸拉满三路供电墙压低 X2 频率（`2,995` vs `3,187 MHz`），同时保持多核满载 16 ms 内全核拉满。
- **TurnipMetal 高 Draw Call 去重缓存与 1.3.0 编译器补丁（`userland/metal/`）**：
  - 在 `Draws.h` / `Draws.mm` 新增全量动态渲染状态、视口/裁剪框与顶点/索引缓冲绑定去重缓存（含对象保活防 ABA 与 ICB 执行后失效保护），大幅削减 WebGL2/ANGLE 重复 `vkCmdSet*` / `vkCmdBindVertexBuffers2` / `vkCmdBindIndexBuffer` 开销。
  - 在 `Capabilities.mm` 补全 `MTLGPUFamilyMetal3` 与 `MacCatalyst1/2`（保持 `WindowServer <= Apple3`）。
  - 合入 `yzddmr6/TurnipMetal 1.3.0` 补丁 `0037`–`0039`（空着色器跳过拷贝、`nir_search` 低位零缓存、`nir_range_analysis` 已知 phi 剪枝）。
- **实机验证（12 GB + 512 GB 天马屏，UniXNU Bench v2.8，Mode 3 / 60 Hz）**：综合再涨 **+432 分冲至 `12,472`**，四大核心维度全线刷新纪录——单核 **`3,459`** / 多核 **`8,170`** / 内存 **`4,490`**（`mem_seq_write` 达 `38.75 GB/s`、`mem_btree_sqlite` 达 `233.78`）/ **TurnipMetal GPU `82,657`**（`gpu_texture_fill` 达 `10.98`、`gpu_raymarch_3d` 达 `4,123`）；实机确认三路 LLCC 全部激活（`[gpu llcc] en=1 gpu=4 htw=3 cpuss=3:2>1 fail=0`）、Edge 小核拥堵骤降 9 倍、Touch ID/双摄/触控笔 2 代/144 Hz 全稳、`therm_cap=0`。

---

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
