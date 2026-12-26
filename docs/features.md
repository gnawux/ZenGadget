# ZenGadget Features

English · [简体中文](features.zh-CN.md)

## Quota aquarium

The waterline shows how much of the current **5-hour quota** remains. As the tank runs low, the ZenMux octopus swims in a smaller space. The aquarium shows the reset countdown, and the touchscreen layout also shows the remaining **7-day quota**.

[![The 1.75C aquarium with the octopus swimming at 68% quota remaining](media/aquarium-offline.jpg)](https://github.com/gnawux/ZenGadget/releases/download/media-v1/aquarium-offline.mp4)

[Watch the offline aquarium demo (25 seconds)](https://github.com/gnawux/ZenGadget/releases/download/media-v1/aquarium-offline.mp4) or [see both screens at 11% remaining](https://github.com/gnawux/ZenGadget/releases/download/media-v1/lcd-amoled-palette-comparison.jpg).

## Day and night palettes

The 2.8C and 1.3-C LCDs use a pale blue background, deeper blue water, and a coral-pink octopus. The AMOLED boards use a dark background and a white octopus. Both palettes are available offline and with live data.

[![The dark 1.75C AMOLED next to the light 2.8C LCD on its printed octopus stand, both at 11% remaining](media/lcd-amoled-palette-comparison.jpg)](https://github.com/gnawux/ZenGadget/releases/download/media-v1/lcd-amoled-palette-comparison.jpg)

Both tanks are low at 11% of the 5-hour quota. The 7-day quota reads 70% on the same page.

## Tap the prism aquarium

The 1.3-C shows the quota and reset countdown through its prism. A light tap makes the water ripple. The octopus tucks its arms, turns about 120°, and darts along its new heading when the water is deep enough. [Prism aquarium design](prism-aquarium-design.md)

## Automatic screen rotation

The 1.8 V2 portrait display flips 180° when turned upside down. The square 2.16 display can face any of four directions. The 1.75C, 1.75-B, and 2.8C round displays snap to 12 clock positions in 30° steps when experimental rotation is enabled. Touch follows the rotated interface. On-device rotation checks for the 1.75-B and 2.8C are pending. [Board support and test status](../hardware/supported-boards.md)

| 1.75C round AMOLED | 1.8 V2 portrait AMOLED |
| --- | --- |
| [![Tilted dashboard on the round 1.75C](media/amoled-1.75c-rotation.jpg)](https://github.com/gnawux/ZenGadget/releases/download/media-v1/amoled-1.75c-rotation.mp4) | [![1.8 V2 with the quota page upright and the horizontal battery meter visible](media/amoled-1.8-v2-flip.jpg)](https://github.com/gnawux/ZenGadget/releases/download/media-v1/amoled-1.8-v2-flip.mp4) |
| [Watch the dashboard rotate as the 1.75C is tilted (15 seconds)](https://github.com/gnawux/ZenGadget/releases/download/media-v1/amoled-1.75c-rotation.mp4) | [Watch the automatic 180° flip (14 seconds)](https://github.com/gnawux/ZenGadget/releases/download/media-v1/amoled-1.8-v2-flip.mp4) |

## Battery and charging indicator

With a battery reading available, portrait and square AMOLED boards show a horizontal meter beside the title at the upper right. Round AMOLED boards show a vertical meter along the right edge. The meter turns red at 20% or below and shows a lightning bolt while charging.

| 1.75C round AMOLED · Right edge | 2.16 square AMOLED · Upper right |
| --- | --- |
| ![Vertical battery meter at 93% on the round 1.75C](media/amoled-1.75c-battery.jpg) | ![Horizontal battery meter at 75% on the square 2.16](media/amoled-2.16-battery.jpg) |

The [1.8 V2 flip video](https://github.com/gnawux/ZenGadget/releases/download/media-v1/amoled-1.8-v2-flip.mp4) also shows the horizontal meter next to the title.

## Three swipeable dashboard pages

On a touchscreen board, swipe left or right to move between the quota aquarium, the PayGo balance and billing-day charges, and the hourly request chart. The chart covers the 24 hours ending at the latest report and shows the reported total and hourly peak.

[![The live 1.75C dashboard on the 24-hour requests page](media/dashboard-live.jpg)](https://github.com/gnawux/ZenGadget/releases/download/media-v1/dashboard-live.mp4)

[Watch the live dashboard demo (14 seconds)](https://github.com/gnawux/ZenGadget/releases/download/media-v1/dashboard-live.mp4)

## Live sync over Wi-Fi

The live firmware refreshes ZenMux data once a minute. Tap the status text on touchscreens or press BOOT on the 1.3-C to refresh sooner. Boards with an encrypted profile can reconnect on power-up and refresh independently of the computer. [USB Wi-Fi setup](../firmware/wifi-setup.md)

The [live dashboard clip](https://github.com/gnawux/ZenGadget/releases/download/media-v1/dashboard-live.mp4) shows the pages after a successful sync.

## 3D-printable octopus stand

The 2.8C has a matching desktop stand shaped like the ZenMux octopus. Two arms hold the round screen, and a channel routes the USB-C cable toward the back. [Model and print notes](../enclosure/esp32-s3-touch-lcd-2.8c-zenmux-octopus-stand/README.md)

[![Five ZenGadget boards together, with the round 2.8C LCD lit on the printed octopus stand and the square 2.16 AMOLED lit beside it](media/board-lineup-octopus-stand.jpg)](https://github.com/gnawux/ZenGadget/releases/download/media-v1/board-lineup-octopus-stand.jpg)

The photo shows the five original boards. The round 2.8C LCD is USB-powered on the printed stand. The square 2.16 AMOLED beside it is running on battery.
