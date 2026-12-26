# ZenGadget

English · [简体中文](README.zh-CN.md)

ZenGadget is an ESP32 desk gadget prototype for checking [ZenMux](https://zenmux.ai) quota and usage at a glance. Touchscreen boards use a three-page dashboard, and the 1.3-C prism board uses a single interactive aquarium. Both layouts support mock data and live ZenMux sync.

## Demos

See the [Features guide](docs/features.md) for the dashboard and hardware features.

Both clips were filmed on the 1.75-inch AMOLED prototype. Select a thumbnail to open the video.

| Offline quota aquarium | Live ZenMux dashboard |
| --- | --- |
| [![The octopus swimming below the waterline at 68% remaining](docs/media/aquarium-offline.jpg)](https://github.com/gnawux/ZenGadget/releases/download/media-v1/aquarium-offline.mp4) | [![The live dashboard showing its 24-hour request chart](docs/media/dashboard-live.jpg)](https://github.com/gnawux/ZenGadget/releases/download/media-v1/dashboard-live.mp4) |
| [Watch the 25-second demo](https://github.com/gnawux/ZenGadget/releases/download/media-v1/aquarium-offline.mp4): tap through mock quota levels, from a full tank to a nearly dry one. | [Watch the 14-second demo](https://github.com/gnawux/ZenGadget/releases/download/media-v1/dashboard-live.mp4): swipe from live quota to PayGo balance and the 24-hour request chart. |

See the [round-screen design sketches](docs/round-screen-concept.md) for the original layout concepts.

The 2.8C and 1.3-C LCDs use a pale blue sky, deeper blue water, and a coral-pink octopus. The AMOLED displays use a dark theme. On the 1.3-C, a light tap on the prism ripples the water and makes the octopus turn and dart away. [Prism aquarium design](docs/prism-aquarium-design.md) · [Desktop simulator](firmware/README.md#desktop-simulator)

## 3D-Printed Stand for the 2.8-Inch LCD

![Concept render of the ZenMux octopus stand with black eyes, shown from the front and rear and with the LCD removed](enclosure/esp32-s3-touch-lcd-2.8c-zenmux-octopus-stand/concept.jpg)

Two tapered tentacles curl around the off-center display. The right arm hides the USB-C plug from the front, with three retainers guiding the cable down to the desk. The raised eyes print in a single color. The OrcaSlicer project uses pink PETG. [Model and design notes](enclosure/esp32-s3-touch-lcd-2.8c-zenmux-octopus-stand/README.md)

## Kage Stand for the 1.75-Inch AMOLED Displays

![Kage stand with the 1.75C and 1.75-B displays, and with the display removed](enclosure/esp32-s3-touch-amoled-1.75-kage-stand/concept.jpg)

The kneeling Kage ninja cradles the display with both hands. There are two cradle sizes for the original 1.75C and 1.75-B cases, with STL models and OrcaSlicer projects for the Neptune 4 Pro. [Models and print settings](enclosure/esp32-s3-touch-amoled-1.75-kage-stand/README.md)

## What It Might Show

- Remaining quota and time until reset for the current subscription window, plus the pay-as-you-go (PayGo) balance.
- Current session count, usage share and quota allocation by model, and request volume over time.
- Agent-related information is a placeholder until the feature is public and the data is available.

These are candidate features. The first release scope and data availability are still open.

## Project Layout

| Directory | Purpose |
| --- | --- |
| `hardware/` | ESP32 and peripheral selection, shopping list, wiring, and prototype notes |
| [`enclosure/`](enclosure/README.md) | Stand and enclosure catalog, models, and slicing guides |
| [`firmware/`](firmware/README.md) | ESP32 firmware, desktop simulator, and setup instructions |
| `docs/` | Requirements, design decisions, and notes that span multiple parts of the project |

## Supported Hardware

To connect a board to a new network, follow the [USB Wi-Fi setup guide](firmware/wifi-setup.md).

- **Waveshare ESP32-S3-Touch-LCD-2.8C (SKU 29086):** 480 × 480 round LCD for desk use.
- **Waveshare ESP32-S3-Touch-AMOLED-1.75C (SKU 33691)** includes a battery and a 466 × 466 round AMOLED.
- **Waveshare ESP32-S3-Touch-AMOLED-1.75-B (SKU 31262):** 466 × 466 round AMOLED with a protective case and a separate firmware profile.
- **Waveshare ESP32-S3-Touch-AMOLED-1.8 V2:** 368 × 448 portrait AMOLED with a battery meter beside the title and automatic 180° rotation.
- **Waveshare ESP32-S3-Touch-AMOLED-2.16:** 480 × 480 square AMOLED with a dark layout, a battery meter beside the title, and four-way rotation.
- **Waveshare ESP32-S3-LCD-1.3-C (SKU 30559):** 240 × 240 LCD with a prism cube, QMI8658 tap detection, and CH343P USB provisioning. [Firmware and setup](firmware/README.md#13-c-prism-aquarium)

All six profiles have synced with ZenMux on-device. The three round profiles offer opt-in rotation in 30° steps. The 2.16 passed a four-way rotation and touch check, and the 1.8 V2 corrected its orientation after an upside-down boot. [Hardware comparison](hardware/board-comparison.md) · [Acceptance checklist](hardware/supported-boards.md) · [Prototype parts list](hardware/prototype-bom.md)

## Next Steps

1. Continue testing the [live dashboard](firmware/README.md#live-zenmux-aquarium-over-wi-fi) for billing-day charges and sustained minute-by-minute refresh. The [desktop simulator](firmware/README.md#desktop-simulator) supports manual refresh.
2. Check the 2.8C during extended desktop use, and check 1.75C charging, runtime, and sleep/wake. Print the stands and test the fit with the 2.8C, 1.75C, and 1.75-B.
