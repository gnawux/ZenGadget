# ZenGadget Features

English · [简体中文](features.zh-CN.md)

## Quota aquarium

The waterline shows how much of the current **5-hour quota** remains. As the tank runs low, the ZenMux octopus swims in a smaller space. The same page shows the reset countdown and the remaining **7-day quota** as text.

*Media to add — A short clip showing the tank at full, half, and low quota, with the weekly figure visible.*

## Day and night palettes

The 2.8C LCD uses a pale blue background, deeper blue water, and a coral-pink octopus. The AMOLED boards use a dark background and a white octopus. Both palettes are available in the offline demo and the live dashboard.

*Media to add — A side-by-side photo of the LCD and an AMOLED board on the quota page.*

## Automatic screen rotation

The 1.8 V2 portrait display flips 180° when turned upside down. The square 2.16 display can face any of four directions. The 1.75C, 1.75-B, and 2.8C round displays snap to 12 clock positions in 30° steps when experimental rotation is enabled. Touch follows the rotated interface. On-device rotation checks for the 1.75-B and 2.8C are pending. [Board support and test status](../hardware/supported-boards.md)

*Media to add — A short clip showing the portrait flip, the square display turning a quarter turn, and a round display settling into a clock position.*

## Battery and charging indicator

With a battery reading available, portrait and square AMOLED boards show a horizontal meter beside the title at the upper right. Round AMOLED boards show a vertical meter along the right edge. The meter turns red at 20% or below and shows a lightning bolt while charging.

*Media to add — A side-by-side photo of the horizontal and vertical meters, with one board charging.*

## Three swipeable dashboard pages

Swipe left or right to move between the quota aquarium, the PayGo balance and billing-day charges, and the hourly request chart. The chart covers the 24 hours ending at the latest report and shows the reported total and hourly peak.

*Media to add — A short clip swiping from Quota to PayGo and Requests.*

## Live sync over Wi-Fi

The live firmware refreshes ZenMux data once a minute. Tap the status text to refresh sooner. Boards with an encrypted profile can reconnect on power-up and refresh independently of the computer. [USB Wi-Fi setup](../firmware/wifi-setup.md)

*Media to add — A clip of the board powering up from a charger and showing the live quota after sync.*

## 3D-printable octopus stand

The 2.8C has a matching desktop stand shaped like the ZenMux octopus. Two arms hold the round screen, and a channel routes the USB-C cable toward the back. [Model and print notes](../enclosure/esp32-s3-touch-lcd-2.8c-zenmux-octopus-stand/README.md)

*Media to add — A front and rear photo of the printed stand with the display installed.*
