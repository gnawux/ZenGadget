# ZenGadget

简体中文 · [English](README.md)

ZenGadget 是一个 ESP32 桌面小摆件原型，用来一眼看清 ZenMux 或其他 AI 服务的用量。首版先用模拟数据，不假设服务已经提供所需的数据接口。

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
| [`firmware/`](firmware/README.md) | ESP32 固件、离线仪表盘和编译说明 |
| `docs/` | 需求、设计决策和跨模块说明 |

## 支持硬件

- **微雪 ESP32-S3-Touch-LCD-2.8C（SKU 29086）**：480 × 480 圆形触摸 LCD，桌面常驻。
- **微雪 ESP32-S3-Touch-AMOLED-1.75C（SKU 33691）**：466 × 466 圆形触摸 AMOLED，含电池，便携使用。

两款均已下单，固件尚未在实机验证。参见[板卡规格与验收清单](hardware/supported-boards.md)和[首版采购清单](hardware/prototype-bom.md)（英文）。

## 接下来

1. 共用的圆屏界面已在两块板的配置下编译通过，[桌面模拟器](firmware/README.md#desktop-simulator)也可以预览真实 ZenMux 数据。
2. 到货后按[上板计划](docs/development-plan.md#after-arrival)分别验证显示和触摸，再量尺寸、做底座或外壳。
3. 离线版上板通过后，再参考 [ZenMux API 调研笔记](docs/zenmux-api-research.md)接入真机数据。
