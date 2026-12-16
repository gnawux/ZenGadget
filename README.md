# ZenGadget

English · [简体中文](README.zh-CN.md)

ZenGadget is an ESP32 desk gadget prototype for checking [ZenMux](https://zenmux.ai) or other AI service usage at a glance. It has a three-page offline demo and an opt-in live dashboard for the 1.75-inch board.

## Demos

Both clips were filmed on the 1.75-inch AMOLED prototype. Select a thumbnail to open the video.

| Offline quota aquarium | Live ZenMux dashboard |
| --- | --- |
| [![The octopus swimming below the waterline at 68% remaining](docs/media/aquarium-offline.jpg)](docs/media/aquarium-offline.mp4) | [![The live dashboard showing its 24-hour request chart](docs/media/dashboard-live.jpg)](docs/media/dashboard-live.mp4) |
| [Watch the 25-second demo](docs/media/aquarium-offline.mp4): tap through mock quota levels, from a full tank to a nearly dry one. | [Watch the 14-second demo](docs/media/dashboard-live.mp4): swipe from live quota to PayGo balance and the 24-hour request chart. |

See the [round-screen design sketches](docs/round-screen-concept.md) for the original layout concepts.

## What It Might Show

- Remaining quota and time until reset for the current subscription window, plus the pay-as-you-go (PayGo) balance.
- Current session count, usage share and quota allocation by model, and request volume over time.
- Agent-related information is a placeholder until the feature is public and the data is available.

These are candidate features. The first release scope and data availability are still open.

## Project Layout

| Directory | Purpose |
| --- | --- |
| `hardware/` | ESP32 and peripheral selection, shopping list, wiring, and prototype notes |
| `enclosure/` | Dimensions, models, and print files for the 3D-printed enclosure |
| [`firmware/`](firmware/README.md) | ESP32 firmware, desktop simulator, and setup instructions |
| `docs/` | Requirements, design decisions, and notes that span multiple parts of the project |

## Supported Hardware

- **Waveshare ESP32-S3-Touch-LCD-2.8C (SKU 29086):** 480 × 480 round LCD for desk use.
- **Waveshare ESP32-S3-Touch-AMOLED-1.75C (SKU 33691):** 466 × 466 round AMOLED with an included battery for portable use.

Firmware builds for both boards. The 1.75C has been tested on-device, including a live quota fetch over a phone hotspot. The 2.8C still needs on-device verification. See [board specs and acceptance tests](hardware/supported-boards.md) and the [prototype parts list](hardware/prototype-bom.md).

## Next Steps

1. Continue testing the [1.75C live dashboard](firmware/README.md#live-zenmux-aquarium-over-wi-fi-175c-bench-test) for billing-day charges and sustained minute-by-minute refresh. The [desktop simulator](firmware/README.md#desktop-simulator) supports manual refresh.
2. Verify the 2.8C display and touch, and check 1.75C charging, runtime, and sleep/wake. Measure both boards before designing a stand or enclosure.
