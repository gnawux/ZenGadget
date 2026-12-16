# ZenGadget development plan

Planning baseline: December 13, 2026. December 14–16 are target work days, not a delivery guarantee. Adjust the bring-up order to whichever board arrives first.

**First milestone:** Both boards can run the same three-page dashboard with mock data and swipe navigation. No Wi-Fi setup, ZenMux account, or finished enclosure is required for this milestone.

**Pre-delivery checkpoint:** Both ZenGadget profiles and both vendor demos build with ESP-IDF v5.5.6. Desktop tests cover both resolutions and manual refresh against the real ZenMux API. The ESP32 firmware remains offline. Display, touch, and sustained operation still need on-device verification.

## Before the boards arrive

| Target | Work | Done when |
| --- | --- | --- |
| Dec 14 — Firmware baseline | Create the ESP-IDF project in `firmware/`. On the installed v5.5.6 toolchain, try compiling each vendor demo for `esp32s3` outside the project. Record the demo revision, working commands and any compatibility issues. Set up explicit 2.8C and 1.75C build profiles with separate output directories. | ZenGadget's starter firmware builds; both vendor-demo build results are recorded, including any blockers. |
| Dec 15 — Shared mock UI | Implement the quota, account and trend pages with one shared LVGL UI and a mock data source. Start on quota; swipe left/right, without auto-rotation. Use a layout that fits both circular displays and simplify chart labels on the smaller one. | All three pages can be reviewed at both screen sizes. Use a host preview if practical; do not make QEMU setup a blocker. |
| Dec 16 — Test cases and board integration | Add mock cases for low 7-day quota, a window that has not started, and stale or missing data. Hook the shared UI to each board's display and touch initialization using that board's demo. | Both target images compile, or the exact blocker is documented. Screen rendering and touch behavior remain unverified until tested on hardware. |

The three pages follow the [round-screen concept](round-screen-concept.md), with mock data shaped by the [ZenMux API research](zenmux-api-research.md):

- **Quota:** 5-hour remaining quota and natural-reset countdown, with a 7-day quota warning. Keep early resets distinct from the countdown; no reset action.
- **Account:** PayGo balance and today's PayGo charges. Leave active session count out; there is no documented source for it.
- **Trend:** Recent 24-hour call counts, with total and two-hour peak. Show unavailable data as missing, not zero.

## After arrival

**December 16, 2026 — 1.75C checkpoint:** The factory app passed the initial display, touch and unplugged battery checks before USB flashing. The shared ZenGadget UI now pairs the ZenMux mark with a two-line heading on all three pages. The 1.75C ran the offline dashboard and then displayed real subscription quota over a phone hotspot. The opt-in test firmware refreshes on demand using a read-only request; PayGo and request history remain unavailable on-device. Charging, live battery runtime, sleep/wake and 2.8C hardware validation are still open.

1. Verify colors, orientation and touch with the factory app or matching vendor demo before flashing ZenGadget. Then verify its three pages and navigation.
2. Use the [board-specific acceptance checklist](../hardware/supported-boards.md#on-device-acceptance-checklist): desk readability and sustained USB operation on 2.8C; charging, unplugged operation and sleep/wake on 1.75C. Measure the hardware before designing stands or covers.
3. Validate balance, usage, cost and the one-minute refresh on the [1.75C USB-provisioned dashboard](../firmware/README.md#live-zenmux-dashboard-over-a-hotspot-175c-bench-test). Keep Wi-Fi configuration and the ZenMux key in RAM, with no flash storage or irreversible eFuse changes. Real keys supplied via environment variables are transient: never display or retain them, write them to device storage, embed them in firmware, or commit them to Git. An exception applies only to a specific key explicitly designated safe for public demo use.

## Deferred investigations

- [ ] [Diagnose the 2.8C RGB LCD scanout jitter](lcd-2.8c-scanout-todo.md) if it returns, or before changing display timings or task affinity.
