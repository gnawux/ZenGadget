# ZenGadget

English · [简体中文](README.zh-CN.md)

ZenGadget is an ESP32 desk gadget prototype for checking ZenMux or other AI service usage at a glance. We are starting with mock data and do not assume the services expose the data we need.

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
| [`firmware/`](firmware/README.md) | ESP32 software, offline dashboard, and build instructions |
| `docs/` | Requirements, design decisions, and notes that span multiple parts of the project |

## Supported Hardware

- **Waveshare ESP32-S3-Touch-LCD-2.8C (SKU 29086):** 480 × 480 round LCD for desk use.
- **Waveshare ESP32-S3-Touch-AMOLED-1.75C (SKU 33691):** 466 × 466 round AMOLED with an included battery for portable use.

Both boards have been ordered; firmware support has not yet been verified on-device. See [board specs and acceptance tests](hardware/supported-boards.md) and the [prototype parts list](hardware/prototype-bom.md).

## Next Steps

1. The shared round-screen dashboard builds for both boards. The [desktop simulator](firmware/README.md#desktop-simulator) can also preview live ZenMux data.
2. On arrival, follow the [bring-up plan](docs/development-plan.md#after-arrival) to verify display and touch. Measure both boards before designing a stand or enclosure.
3. After offline bring-up, use the [ZenMux API research notes](docs/zenmux-api-research.md) to guide on-device integration.
