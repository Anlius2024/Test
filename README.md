# STM32-28BYJ48_YunTai

基于 STM32 与 28BYJ48 步进电机的云台、激光头、目标跟踪与比赛实验工程集合。这个仓库不是单一主线项目，而是按功能分组整理后的多工程仓库，重点是把不同阶段、不同用途的工程区分清楚，方便复用和继续迭代。

配套的 K230 视觉端仓库在这里：

- [Anlius2024/k230_diansai_laser](https://github.com/Anlius2024/k230_diansai_laser)

## 仓库定位

这个仓库主要覆盖几条功能线：

- 基础步进电机控制
- K230 误差驱动的激光头控制
- 云台控制主线
- 曲线拟合、波形观察、调参与实验增强
- 一个单独归档的参考例程

每个工程都保留原本的 Keil 打开方式，不做统一框架改造。默认入口通常是：

- `Project.uvprojx`
- `User/main.c`

## 仓库结构

```text
STM32-28BYJ48_YunTai/
├── projects/
│   ├── fundamentals/
│   │   └── stepper-basic-28byj48/
│   ├── laser-head/
│   │   └── laser-head-k230-pid/
│   ├── gimbal-control/
│   │   ├── gimbal-initial-wiring/
│   │   ├── gimbal-single-timer/
│   │   └── gimbal-multi-pid-prep/
│   └── experiments/
│       ├── gimbal-curve-fitting/
│       └── gimbal-waveform-integration/
└── references/
    └── 2d-gimbal-laser-plotter-stm32/
```

## 工程总览

| 整理后目录 | 原始来源 | 功能定位 | 成熟度 | 适合用途 |
| --- | --- | --- | --- | --- |
| `projects/fundamentals/stepper-basic-28byj48` | `P3-5.STM32+28BYJ48步进电机` | 28BYJ48 基础控制、OLED 菜单显示 | 基础例程 | 从零起步验证步进电机驱动 |
| `projects/laser-head/laser-head-k230-pid` | `步进电机激光头 - 副本` | K230 误差输入 + 双步进电机 PID 控制激光点 | 功能验证版 | 激光头/打靶/误差闭环控制 |
| `projects/gimbal-control/gimbal-initial-wiring` | `云台 初次走线` | 云台早期接线与基础联调版本 | 早期 bring-up | 理解主控与外设接线关系 |
| `projects/gimbal-control/gimbal-single-timer` | `云台 单定时器` | 云台控制主线的单定时器版本，整合 K230、JY61P 等模块 | 主控制线 | 作为云台控制主入口参考 |
| `projects/gimbal-control/gimbal-multi-pid-prep` | `云台 准备多pid调整` | 面向多 PID 调整和姿态控制扩展的版本 | 调参中 | 做更复杂控制策略前的起点 |
| `projects/experiments/gimbal-curve-fitting` | `云台拟合曲线` | 结合视觉侧曲线拟合与激光点轨迹控制 | 实验增强版 | 曲线绘制、路径拟合、K230 联动 |
| `projects/experiments/gimbal-waveform-integration` | `云台整合示波器` | 在云台控制上叠加波形显示、编码器/ADC 观测 | 实验增强版 | 调试、观察波形、做控制验证 |
| `references/2d-gimbal-laser-plotter-stm32` | `1.二自由度云台_激光笔绘图例程（STM32版本）` | 独立参考例程，不并入主开发线 | 参考资料 | 对照思路、借鉴结构 |

## 对应 K230 端程序

K230 视觉端脚本已经整理到：

- [Anlius2024/k230_diansai_laser](https://github.com/Anlius2024/k230_diansai_laser)

对应关系建议按“功能线”理解，而不是强行假设所有工程都一一精确配对：

| STM32 工程 | 对应 K230 脚本 | 说明 |
| --- | --- | --- |
| `projects/laser-head/laser-head-k230-pid` | `programs/targeting/laser-target-control.py` | 主推荐配对，围绕实时 `x_error/y_error` 闭环控制 |
| `projects/laser-head/laser-head-k230-pid` | `programs/targeting/laser-center-align.py` | 同类激光头回中分支，适合先验证误差链路 |
| `projects/laser-head/laser-head-k230-pid` | `programs/targeting/laser-frame-trace.py` | 同一协议族，但更偏任务脚本 |
| `projects/experiments/gimbal-curve-fitting` | `programs/curve-fitting/curve-fit-closed-loop.py` | 曲线提取与闭环拟合配对 |
| `projects/experiments/gimbal-waveform-integration` | `programs/curve-fitting/dynamic-curve-tracking.py` | 动态跟踪、误差输出、`shotOK` 反馈更适合这个实验分支 |
| `projects/experiments/gimbal-waveform-integration` | `programs/curve-fitting/receive-path-and-fit.py` | 适合需要下发路径点并联调观测的场景 |
| `projects/gimbal-control/gimbal-single-timer` | `programs/offline-threshold/offline-threshold-port.py` | 云台 bring-up 和调阈值阶段的配套视觉脚本 |
| `projects/gimbal-control/gimbal-multi-pid-prep` | `programs/offline-threshold/offline-threshold-port.py` | 同一类 K230 误差输入链路 |
| `projects/gimbal-control/gimbal-multi-pid-prep` | `programs/offline-threshold/offline-threshold-ui-v2.py` | 带 UI 的实验版阈值脚本 |

如果你先想把一套链路跑通，推荐从下面这些组合开始：

1. `laser-head-k230-pid` + `laser-target-control.py`
2. `gimbal-curve-fitting` + `curve-fit-closed-loop.py`
3. `gimbal-waveform-integration` + `dynamic-curve-tracking.py`
4. `gimbal-single-timer` + `offline-threshold-port.py`

## 串口接口摘要

从两端仓库代码中已经能较明确确认的核心消息有：

| 方向 | 消息 | 作用 |
| --- | --- | --- |
| K230 -> STM32 | `@x_error:{error_x}%y_error:{error_y}%` | 实时闭环误差 |
| K230 -> STM32 | `@receiveOK` | 路径点批量接收完成确认 |
| K230 -> STM32 | `@shotOK` / `@shot` | 稳定命中或触发类反馈 |
| STM32 -> K230 | `#snap$` | 触发当前识别 / 拟合步骤 |
| STM32 -> K230 | `#begin$ ... #x:<num>y:<num>$ ... #end$` | 下发路径点批次 |

K230 端部分脚本还会发送：

- `@x_error:6666%y_error:6666%`

这个值更像“目标未找到”的特殊状态，不应直接当作正常 PID 误差。

更完整的说明见 K230 仓库文档：

- [communication-protocol.md](https://github.com/Anlius2024/k230_diansai_laser/blob/main/docs/communication-protocol.md)
- [stm32-k230-mapping.md](https://github.com/Anlius2024/k230_diansai_laser/blob/main/docs/stm32-k230-mapping.md)

## 原始目录映射

| 原始目录名 | 整理后位置 | 说明 |
| --- | --- | --- |
| `P3-5.STM32+28BYJ48步进电机` | `projects/fundamentals/stepper-basic-28byj48` | 基础步进电机例程 |
| `步进电机激光头` | 未单独保留 | 与副本存在分化，未作为最终保留版本 |
| `步进电机激光头 - 副本` | `projects/laser-head/laser-head-k230-pid` | 选为保留版本，因主循环更接近 PID 闭环控制 |
| `云台 初次走线` | `projects/gimbal-control/gimbal-initial-wiring` | 云台主线早期版 |
| `云台 单定时器` | `projects/gimbal-control/gimbal-single-timer` | 云台主线中期版 |
| `云台 准备多pid调整` | `projects/gimbal-control/gimbal-multi-pid-prep` | 云台主线调参准备版 |
| `云台拟合曲线` | `projects/experiments/gimbal-curve-fitting` | 曲线拟合实验版 |
| `云台整合示波器` | `projects/experiments/gimbal-waveform-integration` | 示波器/测量整合版 |
| `云台` | 未作为独立工程保留 | 视觉脚本侧能力已在配套 K230 仓库中单独整理说明 |
| `1.二自由度云台_激光笔绘图例程（STM32版本）` | `references/2d-gimbal-laser-plotter-stm32` | 参考例程 |

## 主要硬件

从工程注释和代码中已能确认或较高概率使用到的硬件包括：

- STM32 主控板，主要为 STM32F10x 标准外设库工程
- 28BYJ48 步进电机
- 步进电机驱动板
- 云台双轴机械结构
- 激光头 / 激光模块
- OLED 显示屏
- K230 视觉侧或上位识别输入
- JY61P 姿态传感器
- 按键、LED、串口调试接口
- 编码器 / ADC 观测相关模块

不同工程的硬件组合并不完全一致，复用前请先看对应 `User/main.c` 顶部注释。

## 软件环境

- Keil MDK
- STM32F10x Standard Peripheral Library
- 串口调试工具
- 若使用视觉联动，还需要配套 K230 端脚本环境

## 如何选择起步工程

如果你想复用这个仓库，建议按目标来选：

- 只想先驱动 28BYJ48：从 `projects/fundamentals/stepper-basic-28byj48` 开始
- 想做 K230 误差输入驱动激光头：从 `projects/laser-head/laser-head-k230-pid` 开始
- 想看完整云台控制主线：优先看 `projects/gimbal-control/gimbal-single-timer`，再对照 `gimbal-initial-wiring` 和 `gimbal-multi-pid-prep`
- 想做轨迹拟合或激光绘图：看 `projects/experiments/gimbal-curve-fitting`
- 想做波形观测和调试：看 `projects/experiments/gimbal-waveform-integration`
- 想参考其他人的实现结构：看 `references/2d-gimbal-laser-plotter-stm32`

## 已知限制

- 工程之间没有统一 API 抽象，模块名相似不代表可直接互换
- 某些工程明显处于实验或调参阶段，不代表最终定版
- 部分接线说明仅存在于源码注释中，实际接线仍需结合你的硬件核对
- 视觉侧脚本、K230 输出格式、串口协议需要与你自己的上位/视觉链路一致
- 部分 K230 对照关系属于“同类分支对应”，不代表历史上只存在唯一配套脚本

## License 建议

如果你准备正式长期开源，建议你再补一个明确的 `LICENSE`。这类个人嵌入式实验工程常见选择是：

- `MIT`
- `BSD-3-Clause`

在决定前，请先确认仓库里是否包含需要单独遵守分发条件的第三方代码或库文件。
