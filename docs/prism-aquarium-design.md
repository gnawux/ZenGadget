# Prism aquarium design

English · [简体中文](prism-aquarium-design.zh-CN.md)

This design targets the Waveshare ESP32-S3-LCD-1.3-C, SKU 30559, with the 240 × 240 LCD and prism fitted. The first prototype is a single always-visible quota page driven by local mock data. Input and optical behavior will be checked on the assembled board. [Board specifications](https://www.waveshare.com/esp32-s3-lcd-1.3.htm?sku=30559)

## What you see through the prism

Use a dark background, blue water, and a white octopus as the starting palette. Keep the high-contrast text centered and the edges quiet. The layout below is in **viewing coordinates**, as seen through the front of the prism.

```text
┌──────────────────────────┐
│      5-HOUR QUOTA        │
│                          │
│           68%            │
│     Resets in 02:14      │
│~~~~~~~~~~~~~~~~~~~~~~~~~~│
│          octopus         │
│                          │
└──────────────────────────┘
```

- Start with a 16 px inset and keep the title and percentage above the full waterline. Check actual clipping through the prism before fixing type size and margins.
- The resting waterline follows the **5-hour quota**. A tap only adds a temporary wave around that level. At 0%, the octopus reacts near the floor with a blink and a small recoil. When quota is unavailable, the value is `--` and the tank has no quota-driven animation.
- Keep the image upright for the normal desk position. Check an asymmetric marker and text through the prism, then configure any required rotation or reflection at the display boundary.

## Tap the glass

One light tap on the prism starts one short reaction. It leaves the page and quota values in place.

| Time after recognition | Water | Octopus |
| --- | --- | --- |
| 0–120 ms | The waterline visibly kicks off its resting position. | The octopus tucks its arms and recoils slightly. |
| 120–380 ms | A smaller wave swings back. | With enough room, it makes a short dart inside the water. In shallow water, it mostly stays near the floor. |
| 380–700 ms | The wave decays back to the quota waterline. | Normal swimming or the low-water pose resumes. |

Start with a peak displacement of about 4 logical pixels on a well-filled tank. Limit it as depth decreases and keep the sprite inside the wet region. Use a fixed ripple direction in the first prototype. A single board-mounted IMU gives an impact signal, and the prototype does not need a location on the glass.

## Detecting a tap

1. Reuse the QMI8658 initialization and poll fresh accelerometer samples at the board's existing 250 Hz setting, about every 4 ms. Run sampling outside the LVGL task.
2. Track gravity with a slow low-pass filter. Use the magnitude of the difference between the current sample and that estimate to find a short impact after a quiet interval. Use a high threshold to identify the peak and a lower threshold to confirm that the impact quickly ended. Treat sustained movement as handling. Set the thresholds from measurements with the prism attached.
3. After a recognized tap, suppress repeat triggers for an initial **350 ms** and require a quiet interval before rearming. Coalesce pending events so tapping repeatedly cannot queue a backlog of reactions.
4. Pass a tap event to the existing LVGL animation loop. Add a decaying offset to the surface and a brief recoil to the mascot. Repaint the surface band covering both the previous and current wave extents and invalidate the sprite's old and new positions.

## First on-device session

1. Run the factory or prism demo through the assembled case. Confirm that text reads correctly and that the dry and full waterlines fit when viewed from the desk.
2. Collect short accelerometer traces for quiet idle, light prism taps, slow tilts, placing the board on the desk, and moving the USB cable. Use the same assembled case and desk position throughout. Record peak magnitude, impulse duration, and whether the detector fired.
3. Tune the tap thresholds. Aim for at least 18 detections in 20 deliberate light taps, one reaction per recognized tap, and no reactions in 10 slow tilts or cable movements. Test desk placement separately and record any false triggers.
4. Check the animation at 100%, 50%, 10%, and 0%. Aim for the first visible reaction within 80 ms of the tap and a return to idle in about 700 ms. Once the offline interaction is stable, add the CH343P UART provisioning path and repeat the tests during a live sync.
