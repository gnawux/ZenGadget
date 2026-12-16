# ZenGadget

简体中文 · [English](README.md)

ZenGadget 是一个 ESP32 桌面小摆件原型，用来一眼看清 [ZenMux](https://zenmux.ai) 或其他 AI 服务的用量。当前有三页离线演示，1.75 吋板另有可选的联网仪表盘。

## 实机演示

两段视频均在 1.75 吋 AMOLED 原型机上实拍。点击预览图即可打开视频。

| 离线额度鱼缸 | ZenMux 联网仪表盘 |
| --- | --- |
| [![剩余额度 68%，小章鱼在水里游动](docs/media/aquarium-offline.jpg)](docs/media/aquarium-offline.mp4) | [![联网仪表盘显示过去 24 小时的调用曲线](docs/media/dashboard-live.jpg)](docs/media/dashboard-live.mp4) |
| [看 25 秒演示](docs/media/aquarium-offline.mp4)：点按切换模拟额度，看看满水和快干时的小章鱼。 | [看 14 秒演示](docs/media/dashboard-live.mp4)：左右滑动查看真实额度、PayGo 余额和过去 24 小时的调用曲线。 |

最初的页面布局见[圆屏设计概念](docs/round-screen-concept.md)。

## 想显示什么

- 当前订阅窗口的剩余额度和重置倒计时，以及按量付费（PayGo）余额。
- 当前会话数、各模型的用量占比与配额分配、调用量趋势。
- Agent 相关信息：先作为占位，等功能公开且数据可用后再讨论。

以上都是候选功能，首版范围和各项数据能否获取还没确定。

## 项目目录

| 目录 | 用途 |
| --- | --- |
| `hardware/` | ESP32 和外围硬件的选型、采购清单、接线与原型记录 |
| `enclosure/` | 3D 打印外壳的尺寸、模型和打印文件 |
| [`firmware/`](firmware/README.md) | ESP32 固件、桌面模拟器和配置说明 |
| `docs/` | 需求、设计决策和跨模块说明 |

## 支持硬件

- **微雪 ESP32-S3-Touch-LCD-2.8C（SKU 29086）**：480 × 480 圆形触摸 LCD，桌面常驻。
- **微雪 ESP32-S3-Touch-AMOLED-1.75C（SKU 33691）**：466 × 466 圆形触摸 AMOLED，含电池，便携使用。

两款固件均已编译通过。1.75C 已上板验证，并通过手机热点读到真实额度；2.8C 还待上板验证。参见[板卡规格与验收清单](hardware/supported-boards.md)和[首版采购清单](hardware/prototype-bom.md)（英文）。

## 接下来

1. 继续验证 [1.75C 联网仪表盘](firmware/README.md#live-zenmux-aquarium-over-wi-fi-175c-bench-test)的账单日费用和持续每分钟刷新；[桌面模拟器](firmware/README.md#desktop-simulator)支持手动刷新。
2. 验证 2.8C 的显示和触控，再测 1.75C 的充电、续航和休眠唤醒。量好两块板的尺寸后再做底座或外壳。
