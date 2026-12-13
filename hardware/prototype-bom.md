# Round-screen prototype parts list

Proposed bench setup: one USB-powered integrated display board, without a battery or custom enclosure.

| Item | Quantity | What to buy |
| --- | --- | --- |
| Integrated board | 1 | Waveshare **ESP32-S3-Touch-LCD-2.1**, **flat touch panel**, **SKU 28169**. The 480 × 480 round LCD, single-point capacitive touch, ESP32-S3, 16 MB flash and 8 MB PSRAM are on the same board. Do not substitute curved SKU 30697 for enclosure sizing. |
| USB data cable | 1 if needed | USB-C at the board end; match the other end to the development computer. Use a known data-capable cable, not a charge-only cable. The listed package does not include a USB cable. |
| USB power adapter | 1 if needed | Reuse a 5 V USB adapter for standalone desk use. Not needed for initial development from the computer. |

The vendor's package lists the board, one 12-pin SH1.0 cable and two 4-pin SH1.0 cables. No separate ESP32, LCD, touch controller, programmer, breadboard, battery or SD card is needed for the first UI prototype.

Wait to buy mounting hardware, rubber feet or printing material until the board arrives. Measure the face, mounting points, rear clearance and USB cable exit before designing the enclosure. The flat version's vendor drawing shows a nominal 75 mm front diameter and 53.28 mm visible diameter.

## While the board ships

Start with mock data and build the three [concept pages](../docs/round-screen-concept.md). Use the vendor's ESP-IDF and LVGL examples as board and UI references. On arrival, flash the vendor example first to check the display, touch and orientation, then try the ZenGadget firmware. A successful build does not verify touch or display behavior on the physical board.

## Vendor references

- [Waveshare China store — flat SKU 28169](https://www.waveshare.net/shop/ESP32-S3-Touch-LCD-2.1.htm)
- [Waveshare product specifications, dimensions and package contents](https://www.waveshare.com/esp32-s3-touch-lcd-2.1.htm?sku=28169)
- [Waveshare board documentation and examples](https://www.waveshare.com/wiki/ESP32-S3-Touch-LCD-2.1)
