# Supported hardware targets

ZenGadget builds for the 2.8C LCD, 1.75C AMOLED, 1.75-B AMOLED, 1.8 AMOLED V2, 2.16 AMOLED, and 1.3-C prism LCD. Hardware specifications come from Waveshare.

See the [side-by-side board comparison](board-comparison.md) for CPU, memory, displays, power, microphones, and IMUs across all six models.

The 1.75C's opt-in 12-position rotation has been exercised on the board at 0°, −60°, and −120°. Encrypted Wi-Fi reconfiguration and a ZenMux sync also passed using the [USB setup relay](../firmware/wifi-setup.md#3-start-the-usb-relay-then-enter-setup).

The 1.75-B and 2.8C use the same opt-in 12-position rotation. On-device checks for upright orientation and touch are pending for both, as is a refresh timing check for the 2.8C RGB panel.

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

The **ESP32-S3-Touch-AMOLED-1.8 V2** is a 368 × 448 portrait AMOLED with CO5300/QSPI display, CST820/I²C touch, ESP32-S3R8, 8 MB PSRAM, 16 MB flash, AXP2101 and QMI8658. SKU 29957 includes the 3.7 V battery. Use `amoled-1.8-v2` and check the V2 label on the back; the earlier V1 uses a different display and touch pair.

The **ESP32-S3-Touch-AMOLED-2.16** is a 480 × 480 square AMOLED with CO5300/QSPI display, CST9220/I²C touch, ESP32-S3R8, 8 MB PSRAM, 16 MB flash, AXP2101, and a QMI8658-series IMU. SKU 33969 includes a 3.7 V battery; SKU 33970 does not. Use `amoled-2.16`, not the 480 × 480 round LCD profile.

The **ESP32-S3-LCD-1.3-C (SKU 30559)** uses a 240 × 240 ST7789V2 SPI LCD, ESP32-S3R8, 8 MB PSRAM, and 16 MB flash. The kit includes a plastic case and prism. The board has a QMI8658 IMU, CH343P USB-to-UART bridge, and PL4054 charger with an MX1.25 3.7 V battery connector. It ships without a battery and has no touchscreen. Use the `lcd-1.3c` profile for the single quota page. [Firmware and provisioning](../firmware/README.md#13-c-prism-aquarium)

Sources and bring-up examples:

- **2.8C:** [specifications, outline drawing and package](https://www.waveshare.com/esp32-s3-touch-lcd-2.8c.htm?sku=29086) · [pinout and ESP-IDF examples](https://www.waveshare.com/wiki/ESP32-S3-Touch-LCD-2.8C).
- **1.75C:** [specifications, outline drawing and package](https://www.waveshare.com/esp32-s3-touch-amoled-1.75c.htm?sku=33691) · [hardware and battery installation](https://docs.waveshare.com/ESP32-S3-Touch-AMOLED-1.75C) · [ESP-IDF examples](https://docs.waveshare.com/ESP32-S3-Touch-AMOLED-1.75C/ESP-IDF).
- **1.75-B:** [specifications, outline drawing and package](https://www.waveshare.com/esp32-s3-touch-amoled-1.75.htm?sku=31262) · [hardware and ESP-IDF examples](https://docs.waveshare.com/ESP32-S3-Touch-AMOLED-1.75).
- **1.8 V2:** [specifications and revision identification](https://docs.waveshare.com/ESP32-S3-Touch-AMOLED-1.8) · [ESP-IDF examples](https://github.com/waveshareteam/ESP32-S3-Touch-AMOLED-1.8).
- **2.16:** [specifications and pinout](https://docs.waveshare.com/ESP32-S3-Touch-AMOLED-2.16) · [four-way rotation example](https://github.com/waveshareteam/ESP32-S3-Touch-AMOLED-2.16/tree/main/examples/arduino/examples/05_LVGL_Widgets).
- **1.3-C:** [prism kit and dimensions](https://www.waveshare.com/esp32-s3-lcd-1.3.htm?sku=30559) · [hardware and example code](https://docs.waveshare.com/ESP32-S3-LCD-1.3).

## Firmware split

- The touchscreen boards use the shared LVGL UI for the [three concept pages](../docs/round-screen-concept.md). The 1.3-C shares the aquarium renderer and uses a [single-page layout](../docs/prism-aquarium-design.md). Select the board at build time. AMOLED boards share the battery monitor and use board-specific Waveshare BSPs for display and touch.
- Keep display initialization, buffer configuration, touch-coordinate mapping and brightness or sleep control in the board-specific code. Use each vendor example as the starting point for pins, bus settings and orientation; record the example and ESP-IDF versions that actually work.
- Use the usable circle, not just the pixel grid, to size and place content. Keep quota and reset time prominent on both screens. On the physically smaller 1.75C, simplify chart labels before reducing text size.
- Start with a low-brightness always-on profile for the 2.8C and an idle dim/sleep profile for the 1.75C. Treat wake behavior and battery runtime as test results, not assumptions.

## On-device acceptance checklist

- [ ] **Each touchscreen board:** Record SKU and PCB revision. Use the vendor demo to confirm boot logs, colors, orientation, and touch.
- [ ] **Each touchscreen board:** Build and flash the matching ZenGadget image. With mock data, check all three pages for clipping, tap/swipe alignment, horizontal paging in both directions, and legibility at the intended viewing distance.
- [ ] **2.8C:** Run from desk USB power at the intended low brightness; check for flicker or resets while paging and refreshing mock data. Measure mounting points, rear clearance and USB cable exit before designing the stand.
- [ ] **AMOLED boards:** Install the battery per the vendor guide if supplied separately. Check USB charging, operation unplugged, idle dim/sleep and wake. Record brightness, Wi-Fi and refresh settings when measuring runtime.
- [x] **1.75-B:** Flash the 16 MB live profile, initialize encrypted storage, and confirm an encrypted configuration save and a successful ZenMux sync over Wi-Fi.
- [x] **1.8 V2:** Boot the dashboard, confirm 0°/180° rotation including an upside-down restart, and confirm an encrypted configuration save and successful ZenMux sync.
- [ ] **1.8 V2:** Check all four screen edges, touch and swipes at both orientations, flat and sideways stability, battery and charge indication, and Wi-Fi reconnection after a full power cycle.
- [x] **2.16:** Verify square rendering and touch in all four orientations, then confirm an encrypted configuration save and successful ZenMux sync.
- [ ] **2.16:** Verify charging indication, orientation stability when flat or diagonal, and automatic Wi-Fi reconnection after a full power cycle.
- [x] **1.3-C:** Verify the 16 MB factory backup against flash before the first write. Confirm correct coral-pink color through the prism, the tap-triggered turn on-device, and live ZenMux quota via CH343P provisioning.
- [ ] **1.3-C:** Verify encrypted save and automatic sync after a full power cycle, BOOT-based Wi-Fi reconfiguration, and tap false positives from desk movement.
