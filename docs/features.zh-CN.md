# ZenGadget 功能

简体中文 · [English](features.md)

## 额度鱼缸

水位表示当前 **5 小时窗口**的剩余额度。水位越低，ZenMux 小章鱼能游动的空间越小。鱼缸页显示重置倒计时，触屏版还显示 **7 天窗口**的剩余百分比。

[![1.75C 离线演示，剩余额度 68%，小章鱼在水里游动](media/aquarium-offline.jpg)](https://github.com/gnawux/ZenGadget/releases/download/media-v1/aquarium-offline.mp4)

[看 25 秒离线鱼缸演示](https://github.com/gnawux/ZenGadget/releases/download/media-v1/aquarium-offline.mp4)，也可以[看两块屏幕在剩余 11% 时的实拍](https://github.com/gnawux/ZenGadget/releases/download/media-v1/lcd-amoled-palette-comparison.jpg)。

## 白天与夜间配色

2.8C 和 1.3-C LCD 使用浅蓝背景、较深的蓝色海水和珊瑚粉章鱼。AMOLED 板使用深色背景和白色章鱼。两种配色都适用于离线和联网模式。

[![深色的 1.75C AMOLED 和装在打印章鱼支架上的浅色 2.8C LCD，两块屏都显示剩余 11%](media/lcd-amoled-palette-comparison.jpg)](https://github.com/gnawux/ZenGadget/releases/download/media-v1/lcd-amoled-palette-comparison.jpg)

两块屏的 5 小时额度都只剩 11%，水位贴近缸底。同一页显示 7 天额度还剩 70%。

## 轻敲棱镜鱼缸

透过 1.3-C 的棱镜可以看额度和重置倒计时。轻敲棱镜，水面会晃动，小章鱼缩起腕足、转约 120°。水够深时，它会沿新方向加速游一小段。[棱镜鱼缸设计](prism-aquarium-design.zh-CN.md)

## 屏幕自动旋转

1.8 V2 长方形竖屏倒置时自动翻转 180°。2.16 正方形屏支持四向旋转。1.75C、1.75-B 和 2.8C 圆屏启用实验选项后，以 30° 为一档，支持整圈 12 个钟点方向。旋转后触摸操作会跟随界面方向。1.75-B 和 2.8C 的旋转仍待实机验证。[板卡支持与测试状态](../hardware/supported-boards.md)

| 1.75C 圆形 AMOLED | 1.8 V2 长方形 AMOLED |
| --- | --- |
| [![1.75C 圆屏上的倾斜界面](media/amoled-1.75c-rotation.jpg)](https://github.com/gnawux/ZenGadget/releases/download/media-v1/amoled-1.75c-rotation.mp4) | [![1.8 V2 显示正向额度页，标题旁能看到横置电量条](media/amoled-1.8-v2-flip.jpg)](https://github.com/gnawux/ZenGadget/releases/download/media-v1/amoled-1.8-v2-flip.mp4) |
| [看 1.75C 倾斜时界面自动旋转（15 秒）](https://github.com/gnawux/ZenGadget/releases/download/media-v1/amoled-1.75c-rotation.mp4) | [看倒置后自动翻转 180°（14 秒）](https://github.com/gnawux/ZenGadget/releases/download/media-v1/amoled-1.8-v2-flip.mp4) |

## 电量与充电提示

有电量读数时，长方形和正方形 AMOLED 屏在右上角、标题旁显示横置电量条，圆形 AMOLED 屏在右侧显示竖置电量条。电量降到 20% 或以下时变红，充电时显示闪电标记。

| 1.75C 圆屏 · 右侧竖置 | 2.16 正方形屏 · 右上角横置 |
| --- | --- |
| ![1.75C 圆屏右侧的竖电量条显示 93%](media/amoled-1.75c-battery.jpg) | ![2.16 正方形屏右上角的横电量条显示 75%](media/amoled-2.16-battery.jpg) |

[1.8 V2 翻转视频](https://github.com/gnawux/ZenGadget/releases/download/media-v1/amoled-1.8-v2-flip.mp4)里也能看到标题旁的横置电量条。

## 滑动切换三页数据

在触屏板上左右滑动，可以在额度鱼缸、PayGo 余额与账单日费用、调用曲线之间切换。曲线覆盖截至最新上报时的 24 小时，并显示已上报的调用总量和单小时峰值。

[![联网版 1.75C 显示过去 24 小时的调用曲线](media/dashboard-live.jpg)](https://github.com/gnawux/ZenGadget/releases/download/media-v1/dashboard-live.mp4)

[看 14 秒联网仪表盘演示](https://github.com/gnawux/ZenGadget/releases/download/media-v1/dashboard-live.mp4)

## Wi-Fi 联网同步

联网固件每分钟刷新一次 ZenMux 数据。触屏板可点按状态文字立即刷新，1.3-C 则短按 BOOT。加密保存配置后，板子每次通电会自动连 Wi-Fi，可以脱离电脑独立刷新。[USB 配网指南](../firmware/wifi-setup.zh-CN.md)

[联网仪表盘视频](https://github.com/gnawux/ZenGadget/releases/download/media-v1/dashboard-live.mp4)展示了同步成功后的三页数据。

## 可 3D 打印的章鱼支架

2.8C 有一个 ZenMux 小章鱼造型的桌面支架。两只腕足托住圆屏，USB-C 数据线沿导线槽从后方引出。[模型与打印说明](../enclosure/esp32-s3-touch-lcd-2.8c-zenmux-octopus-stand/README.md)

[![五块板的合照，圆形 2.8C LCD 亮着装在打印章鱼支架上，旁边亮着的是正方形 2.16 AMOLED](media/board-lineup-octopus-stand.jpg)](https://github.com/gnawux/ZenGadget/releases/download/media-v1/board-lineup-octopus-stand.jpg)

合照里是最初的五块板。圆形 2.8C LCD 装在打印支架上，由 USB 供电。旁边亮着的正方形 2.16 AMOLED 由电池供电。
