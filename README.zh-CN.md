# ZenGadget

简体中文 · [English](README.md)

ZenGadget 是一个 ESP32 桌面小摆件，用来一眼看清 [ZenMux](https://zenmux.ai) 的额度和用量。触屏板有三页仪表盘，1.3-C 棱镜板有单页互动鱼缸。两种布局都支持模拟数据和 ZenMux 联网同步。

## 实机演示

各项仪表盘和硬件功能见[功能介绍](docs/features.zh-CN.md)。

两段视频均在 1.75 吋 AMOLED 原型机上实拍。点击预览图即可打开视频。

| 离线额度鱼缸 | ZenMux 联网仪表盘 |
| --- | --- |
| [![剩余额度 68%，小章鱼在水里游动](docs/media/aquarium-offline.jpg)](https://github.com/gnawux/ZenGadget/releases/download/media-v1/aquarium-offline.mp4) | [![联网仪表盘显示过去 24 小时的调用曲线](docs/media/dashboard-live.jpg)](https://github.com/gnawux/ZenGadget/releases/download/media-v1/dashboard-live.mp4) |
| [看 25 秒演示](https://github.com/gnawux/ZenGadget/releases/download/media-v1/aquarium-offline.mp4)：点按切换模拟额度，看看满水和快干时的小章鱼。 | [看 14 秒演示](https://github.com/gnawux/ZenGadget/releases/download/media-v1/dashboard-live.mp4)：左右滑动查看真实额度、PayGo 余额和过去 24 小时的调用曲线。 |

最初的页面布局见[圆屏设计概念](docs/round-screen-concept.md)。

2.8C 和 1.3-C LCD 使用浅蓝背景、较深的蓝色海水和珊瑚粉章鱼，AMOLED 使用深色主题。轻敲 1.3-C 的棱镜，水面会晃动，小章鱼转身游开。[棱镜鱼缸设计](docs/prism-aquarium-design.zh-CN.md) · [桌面模拟器](firmware/README.md#desktop-simulator)

## 2.8 吋 LCD 的 3D 打印支架

![黑眼睛版 ZenMux 章鱼支架效果图，含装机正面、背面和空架](enclosure/esp32-s3-touch-lcd-2.8c-zenmux-octopus-stand/concept.jpg)

ZenMux 小章鱼用六只触手着地，两只上举的触手沿偏向右侧的圆屏逐渐收细，末端向外卷起。右触手从正面挡住 USB-C 插头，背面三处卡位把线引到桌面。立体眼睛可单色打印，附粉色 PETG 的 OrcaSlicer 工程。[模型与设计说明](enclosure/esp32-s3-touch-lcd-2.8c-zenmux-octopus-stand/README.md)

## 1.75 吋 AMOLED 的 Kage 忍者支架

![Kage 忍者支架装上 1.75C、空架和装上 1.75-B 的效果图](enclosure/esp32-s3-touch-amoled-1.75-kage-stand/concept.jpg)

Kage 忍者单膝跪地，双手托住圆屏。掌托按 1.75C 和 1.75-B 的原装外壳分别建模，提供 STL 和适用于 Neptune 4 Pro 的 OrcaSlicer 工程。[模型与打印设置](enclosure/esp32-s3-touch-amoled-1.75-kage-stand/README.md)

## 想显示什么

- 当前订阅窗口的剩余额度和重置倒计时，以及按量付费（PayGo）余额。
- 当前会话数、各模型的用量占比与配额分配、调用量趋势。
- Agent 相关信息：先作为占位，等功能公开且数据可用后再讨论。

以上都是候选功能，首版范围和各项数据能否获取还没确定。

## 项目目录

| 目录 | 用途 |
| --- | --- |
| `hardware/` | ESP32 和外围硬件的选型、采购清单、接线与原型记录 |
| [`enclosure/`](enclosure/README.md) | 支架与外壳索引、模型及切片指南 |
| [`firmware/`](firmware/README.md) | ESP32 固件、桌面模拟器和配置说明 |
| `docs/` | 需求、设计决策和跨模块说明 |

## 支持硬件

板子换网络时，参见 [USB 配网指南](firmware/wifi-setup.zh-CN.md)。

- **微雪 ESP32-S3-Touch-LCD-2.8C（SKU 29086）**：480 × 480 圆形触摸 LCD，桌面常驻。
- **微雪 ESP32-S3-Touch-AMOLED-1.75C（SKU 33691）** 配有 466 × 466 圆形触摸 AMOLED 和电池。
- **微雪 ESP32-S3-Touch-AMOLED-1.75-B（SKU 31262）**：466 × 466 圆形触摸 AMOLED，带保护壳，使用独立固件配置。
- **微雪 ESP32-S3-Touch-AMOLED-1.8 V2**：368 × 448 竖屏 AMOLED，电量条在标题右侧，支持自动 180° 翻转。
- **微雪 ESP32-S3-Touch-AMOLED-2.16**：480 × 480 方形 AMOLED，暗色布局，电量条在标题右侧，支持四向旋转。
- **微雪 ESP32-S3-LCD-1.3-C（SKU 30559）**：240 × 240 LCD 配棱镜，QMI8658 识别轻敲，通过 CH343P 串口配网。[固件与配网说明](firmware/README.md#13-c-prism-aquarium)

六款板都已完成真实数据同步。三款圆屏可选启用每 30° 一档的自动旋转。2.16 已通过四向旋转和触摸实机测试，1.8 V2 已确认倒置开机能纠正显示方向。[板卡特性对比](hardware/board-comparison.md) · [板卡验收清单](hardware/supported-boards.md) · [首版采购清单](hardware/prototype-bom.md)

## 接下来

1. 继续验证[联网仪表盘](firmware/README.md#live-zenmux-aquarium-over-wi-fi)的账单日费用和持续每分钟刷新；[桌面模拟器](firmware/README.md#desktop-simulator)支持手动刷新。
2. 测试 2.8C 长时间桌面运行，以及 1.75C 的充电、续航和休眠唤醒。打印支架并试装 2.8C、1.75C 和 1.75-B。
