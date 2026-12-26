# Supported board comparison

The six Waveshare boards below run ZenGadget on the same ESP32-S3 platform. The table separates **hardware capabilities** from features the **current firmware** uses.

| Feature | 2.8C LCD | 1.75C AMOLED | 1.75-B AMOLED | 1.8 V2 AMOLED | 2.16 AMOLED | 1.3-C Prism LCD |
| --- | --- | --- | --- | --- | --- | --- |
| Firmware profile | `lcd-2.8c` | `amoled-1.75c` | `amoled-1.75b` | `amoled-1.8-v2` | `amoled-2.16` | `lcd-1.3c` |
| CPU | ESP32-S3R8, dual-core Xtensa LX7, up to 240 MHz | Same | Same | Same | Same | Same |
| Internal SRAM / PSRAM | 512 KB / 8 MB | 512 KB / 8 MB | 512 KB / 8 MB | 512 KB / 8 MB | 512 KB / 8 MB | 512 KB / 8 MB |
| Flash | 16 MB | **32 MB** | 16 MB | 16 MB | 16 MB | 16 MB |
| Display | 2.8″ round IPS LCD, 480 × 480 | 1.75″ round AMOLED, 466 × 466 | 1.75″ round AMOLED, 466 × 466 | 1.8″ portrait AMOLED, 368 × 448 | 2.16″ square AMOLED, 480 × 480 | 1.3″ square LCD, 240 × 240, prism cube |
| Approx. pixel density | 171 PPI | 266 PPI | 266 PPI | 322 PPI | 314 PPI | 261 PPI |
| Display driver / bus | ST7701 / RGB | CO5300 / QSPI | CO5300 / QSPI | CO5300 / QSPI | CO5300 / QSPI | ST7789V2 / SPI |
| Capacitive touch (I²C) | GT911 | CST9217 | CST9217 | CST820 | CST9220 | None |
| Power and charging | USB-C or 3.7 V Li-ion; onboard charger | USB-C or 3.7 V Li-ion; AXP2101 | USB-C or 3.7 V Li-ion; AXP2101 | USB-C or 3.7 V Li-ion; AXP2101 | USB-C or 3.7 V Li-ion; AXP2101 | USB-C or 3.7 V Li-ion; PL4054 |
| Battery in package | No, SKU 29086 | Yes, SKU 33691; no, SKU 33692 | No, SKU 31262 | Yes, SKU 29957; no, SKU 29958 | Yes, SKU 33969; no, SKU 33970 | No, SKU 30559 |
| Onboard microphones | None documented; onboard buzzer is output only | Dual microphones, ES7210 ADC | Dual microphones, ES7210 ADC | One analog microphone, ES8311 codec | Dual microphones, ES7210 ADC | None |
| IMU | QMI8658 | QMI8658 | QMI8658 | QMI8658 | QMI8658A / QMI8658C | QMI8658 |
| Battery meter in ZenGadget | Not implemented | Right-edge vertical bar | Right-edge vertical bar | Horizontal bar beside the title | Horizontal bar beside the title | Not implemented |
| Auto rotation in ZenGadget | 12 positions (experimental, opt-in) | 12 positions (experimental, opt-in) | 12 positions (experimental, opt-in) | 0° / 180° | 0° / 90° / 180° / 270° | Fixed prism orientation |
| USB provisioning | Native USB Serial/JTAG | Native USB Serial/JTAG | Native USB Serial/JTAG | Native USB Serial/JTAG | Native USB Serial/JTAG | CH343P / UART0 |

- Pixel density is estimated from the nominal diameter for round screens and the nominal diagonal for rectangular screens. It is not a measurement of the active panel.
- All six boards have a six-axis IMU (a three-axis accelerometer and a three-axis gyroscope). Automatic rotation is enabled by default on the 1.8 V2 and 2.16. The three round boards use 30° steps when the experimental build flag is enabled. ZenGadget does not record audio on any board.
- Each board has a two-pin MX1.25 connector for its main battery. Check connector polarity and available space before buying or swapping batteries. Battery inclusion depends on the SKU, not the display or touch revision.
- The 1.8 entry is for **V2** only. V1 uses SH8601 / FT3168. The 2.8C and 2.16 have the same pixel dimensions but different shapes, interfaces, and firmware images.

- The 1.3-C uses its IMU to detect taps on the prism. BOOT starts a manual refresh or, on the encrypted profile, opens setup when held and released.

## Sources

- [2.8C board documentation](https://docs.waveshare.com/ESP32-S3-Touch-LCD-2.8C) and [SKU 29086 package list](https://www.waveshare.com/esp32-s3-touch-lcd-2.8c.htm?sku=29086)
- [1.75C board documentation](https://docs.waveshare.com/ESP32-S3-Touch-AMOLED-1.75C)
- [1.75-B board family documentation](https://docs.waveshare.com/ESP32-S3-Touch-AMOLED-1.75) and [SKU 31262 package list](https://www.waveshare.com/esp32-s3-touch-amoled-1.75.htm?sku=31262)
- [1.8 V2 board and revision documentation](https://docs.waveshare.com/ESP32-S3-Touch-AMOLED-1.8) and [battery options](https://www.waveshare.com/esp32-s3-touch-amoled-1.8.htm?sku=29957)
- [2.16 board documentation](https://docs.waveshare.com/ESP32-S3-Touch-AMOLED-2.16) and [battery options](https://www.waveshare.com/esp32-s3-touch-amoled-2.16.htm?sku=33969)

- [1.3-C SKU 30559 with prism](https://www.waveshare.com/esp32-s3-lcd-1.3.htm?sku=30559) and [hardware and GPIO documentation](https://docs.waveshare.com/ESP32-S3-LCD-1.3)

See also: [board bring-up and acceptance checks](supported-boards.md) and [firmware build and setup](../firmware/README.md).
