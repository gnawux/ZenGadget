# ZenGadget

English · [简体中文](README.zh-CN.md)

ZenGadget is a planned ESP32 desk gadget for checking ZenMux or other AI service usage at a glance. The project is just getting started: no parts have been selected, no purchases are planned yet, and we aren't assuming the services expose the data we need.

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
| `firmware/` | ESP32 software for display, connectivity, and data integration |
| `docs/` | Requirements, design decisions, and notes that span multiple parts of the project |

## Next Steps

See the [round-screen UI concept](docs/round-screen-concept.md) and [prototype parts list](hardware/prototype-bom.md).

1. Decide what the first version should show and what it needs for display, power, and placement, then make a shopping list.
2. Prototype the hardware and confirm component placement, dimensions, and connector access before designing the enclosure.
3. Use mock data to try out the interface, then investigate service APIs and connect the data they actually provide.
