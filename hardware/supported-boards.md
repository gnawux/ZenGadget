# Supported hardware targets

ZenGadget builds for the original 2.8C and 1.75C prototypes and the 1.75-B. Specs are from Waveshare, not measurements of the units ordered.

| Spec | Desk display | Portable display |
| --- | --- | --- |
| Waveshare model | ESP32-S3-Touch-LCD-2.8C | ESP32-S3-Touch-AMOLED-1.75C |
| Ordered variant | **SKU 29086**, with touch | **SKU 33691**, with internal battery included |
| MCU and memory | ESP32-S3, 16 MB flash, 8 MB PSRAM | ESP32-S3, 32 MB flash, 8 MB PSRAM |
| Round panel | 2.8-inch IPS LCD, **480 × 480** | 1.75-inch AMOLED, **466 × 466** |
| Visible diameter / density | 70.13 mm / ~174 PPI | 43.76 mm / ~270 PPI |
| Display interface and driver | RGB / ST7701 | QSPI / CO5300 |
| Capacitive touch | I²C / GT911 | I²C / CST9217 |
| Prototype power | USB-C, desk use | USB-C or included internal 3.7 V Li-ion battery |
| Mechanical reference | Front Ø95.86 mm nominal; rear M2 mounting points | Aluminum case Ø55 mm × 15.05 mm nominal |

The **ESP32-S3-Touch-AMOLED-1.75-B (SKU 31262)** is the standard 1.75 board with a protective case and an 8 Ω, 2 W speaker. It has a 466 × 466 CO5300/CST9217 display, 8 MB PSRAM, 16 MB flash, a microSD slot, and an AXP2101 with a 3.7 V battery connector. Waveshare does not list a battery in the package. Use the separate `amoled-1.75b` profile: display/touch reset are GPIO39/GPIO40 on the B and GPIO1/GPIO2 on the C.

Sources and bring-up examples:

- **2.8C:** [specifications, outline drawing and package](https://www.waveshare.com/esp32-s3-touch-lcd-2.8c.htm?sku=29086) · [pinout and ESP-IDF examples](https://www.waveshare.com/wiki/ESP32-S3-Touch-LCD-2.8C).
- **1.75C:** [specifications, outline drawing and package](https://www.waveshare.com/esp32-s3-touch-amoled-1.75c.htm?sku=33691) · [hardware and battery installation](https://docs.waveshare.com/ESP32-S3-Touch-AMOLED-1.75C) · [ESP-IDF examples](https://docs.waveshare.com/ESP32-S3-Touch-AMOLED-1.75C/ESP-IDF).
- **1.75-B:** [specifications, outline drawing and package](https://www.waveshare.com/esp32-s3-touch-amoled-1.75.htm?sku=31262) · [hardware and ESP-IDF examples](https://docs.waveshare.com/ESP32-S3-Touch-AMOLED-1.75).

## Firmware split

- Use one shared LVGL UI and mock data source for the [three concept pages](../docs/round-screen-concept.md). Select the board at build time and produce one firmware image per board. The two AMOLED profiles share a wrapper, but each uses its own Waveshare BSP for display and touch initialization.
- Keep display initialization, buffer configuration, touch-coordinate mapping and brightness or sleep control in the board-specific code. Use each vendor example as the starting point for pins, bus settings and orientation; record the example and ESP-IDF versions that actually work.
- Use the usable circle, not just the pixel grid, to size and place content. Keep quota and reset time prominent on both screens. On the physically smaller 1.75C, simplify chart labels before reducing text size.
- Start with a low-brightness always-on profile for the 2.8C and an idle dim/sleep profile for the 1.75C. Treat wake behavior and battery runtime as test results, not assumptions.

## On-device acceptance checklist

- [ ] **Each board:** Record SKU and PCB revision, then flash its vendor demo over USB. Confirm boot logs, correct colors, upright orientation and responsive touch before trying ZenGadget.
- [ ] **Each board:** Build and flash the matching ZenGadget image. With mock data, check all three pages for clipping, tap/swipe alignment, horizontal paging in both directions and legibility at the intended viewing distance.
- [ ] **2.8C:** Run from desk USB power at the intended low brightness; check for flicker or resets while paging and refreshing mock data. Measure mounting points, rear clearance and USB cable exit before designing the stand.
- [ ] **AMOLED boards:** Install the battery per the vendor guide if supplied separately. Check USB charging, operation unplugged, idle dim/sleep and wake. Record brightness, Wi-Fi and refresh settings when measuring runtime.
- [x] **1.75-B:** Flash the 16 MB live profile, initialize encrypted storage, and confirm an encrypted configuration save and a successful ZenMux sync over Wi-Fi.
