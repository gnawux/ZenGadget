# Round-screen prototype parts list

The two boards below have been ordered. See [supported hardware targets](supported-boards.md) for specifications, vendor examples and the on-device acceptance checklist.

| Item | Quantity | Variant or accessory |
| --- | --- | --- |
| Desk display | 1 ordered | Waveshare **ESP32-S3-Touch-LCD-2.8C**, **SKU 29086** (with touch). |
| Portable display | 1 ordered | Waveshare **ESP32-S3-Touch-AMOLED-1.75C**, **SKU 33691** (battery included). |
| USB data cable | 1 shared, or 2 for simultaneous use | USB-C at the board end; match the other end to the computer or adapter. Neither package lists a USB data cable. |
| USB power adapter | 1 if needed | Reuse a 5 V USB adapter for standalone desk use. Not needed for initial development from the computer. |

The 2.8C package lists the board and SH1.0 breakout cables. The ordered 1.75C package includes the device, a lanyard and the battery. No separate ESP32, display, touch controller, programmer, breadboard, battery or SD card is needed for the first UI prototype.

Wait for the boards before buying mounting hardware or printing material. Measure the 2.8C for a desk stand or back cover. Keep the 1.75C in its original case and decide after testing whether it needs a dock.

## While the board ships

Start with mock data and build the three [concept pages](../docs/round-screen-concept.md). Use the [board-specific bring-up checklist](supported-boards.md#on-device-acceptance-checklist) once each board arrives.
