# STM32-28BYJ48_YunTai

基于 STM32 与 28BYJ48 步进电机的云台、激光头、目标跟踪与比赛实验工程集合。这个仓库不是单一主线项目，而是按功能分组整理后的多工程仓库，重点是把不同阶段、不同用途的工程区分清楚，方便复用和继续迭代。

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
| `projects/experiments/gimbal-curve-fitting` | `云台拟合曲线` + `云台/拟合任意曲线.py` | 结合视觉侧曲线拟合与激光点轨迹控制 | 实验增强版 | 曲线绘制、路径拟合、K230 联动 |
| `projects/experiments/gimbal-waveform-integration` | `云台整合示波器` | 在云台控制上叠加波形显示、编码器/ADC 观测 | 实验增强版 | 调试、观察波形、做控制验证 |
| `references/2d-gimbal-laser-plotter-stm32` | `1.二自由度云台_激光笔绘图例程（STM32版本）` | 独立参考例程，不并入主开发线 | 参考资料 | 对照思路、借鉴结构 |


## 主要硬件

- STM32 主控板，主要为 STM32F103c8t6 标准外设库工程
- 28BYJ48 步进电机
- 步进电机驱动板
- 云台双轴机械结构
- 激光头 / 激光模块
- OLED 显示屏
- K230 视觉侧或上位识别输入
- JY61P 姿态传感器
- 按键、LED、串口调试接口
- 编码器 / ADC 观测相关模块（示波器整合版）

不同工程的硬件组合并不完全一致，复用前请先看对应 `User/main.c` 顶部注释。

## 软件环境

- Keil MDK
- STM32F10x Standard Peripheral Library
- 串口调试工具
- 若使用曲线拟合实验链路，还需要配套视觉侧脚本环境

备注：

- `projects/experiments/gimbal-curve-fitting/tools/拟合任意曲线.py` 是视觉侧/主机侧辅助脚本，不是 Keil 工程的一部分。
- 仓库只做工程归档与说明整理，不保证所有工程可以在同一套硬件上无修改直接互换运行。

## 如何选择起步工程

如果你想复用这个仓库，建议按目标来选：

- 只想先驱动 28BYJ48：从 `projects/fundamentals/stepper-basic-28byj48` 开始
- 想做 K230 误差输入驱动激光头：从 `projects/laser-head/laser-head-k230-pid` 开始
- 想看完整云台控制主线：优先看 `projects/gimbal-control/gimbal-single-timer`，再对照 `gimbal-initial-wiring` 和 `gimbal-multi-pid-prep`
- 想做轨迹拟合或激光绘图：看 `projects/experiments/gimbal-curve-fitting`
- 想做波形观测和调试：看 `projects/experiments/gimbal-waveform-integration`
- 想参考标准例程的实现结构：看 `references/2d-gimbal-laser-plotter-stm32`

## 工程差异说明

### 基础步进电机控制线

`stepper-basic-28byj48` 更偏教学和基础验证，重点是：

- OLED 菜单交互
- 步进电机正反转与停止
- 适合作为硬件打通的起点

### 激光头目标跟踪线

`laser-head-k230-pid` 关注的是：

- 接收 K230 返回的误差数据
- 用双步进电机控制激光点运动
- 用 PID 做误差收敛

### 云台控制主线

这条线建议按顺序理解：

- `gimbal-initial-wiring`：早期接线和基础联调
- `gimbal-single-timer`：主线控制版本，整合更多外设
- `gimbal-multi-pid-prep`：向更复杂姿态控制和多 PID 调整过渡

### 实验增强线

- `gimbal-curve-fitting`：加入曲线拟合、路径点生成、视觉协同
- `gimbal-waveform-integration`：加入波形显示与观测能力，更偏调试和测试



## 已知限制

- 某些工程处于实验或调参阶段，不代表最终定版
- 部分接线说明仅存在于源码注释中，实际接线仍需结合你的硬件核对
- 视觉侧脚本、K230 输出格式、串口协议需要与你自己的上位/视觉链路一致

