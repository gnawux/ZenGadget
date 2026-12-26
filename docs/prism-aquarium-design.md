# Prism aquarium design

English · [简体中文](prism-aquarium-design.zh-CN.md)

The Waveshare ESP32-S3-LCD-1.3-C, SKU 30559, uses a single 240 × 240 quota page viewed through the prism. Offline builds use mock data. Live builds show the 5-hour ZenMux quota and reset countdown. [Board specifications](https://www.waveshare.com/esp32-s3-lcd-1.3.htm?sku=30559) · [Firmware setup](../firmware/README.md#13-c-prism-aquarium)

## What you see through the prism

Use the 2.8C Day palette with a pale blue background, deeper blue water, and a coral-pink octopus. Keep the high-contrast text centered and the edges quiet. The layout below is in **viewing coordinates**, as seen through the front of the prism.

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
- Keep the image upright for the normal desk position. The current display driver uses a fixed vertical mirror and an 80-row offset. RGB channel order was verified by checking the coral-pink octopus through the assembled prism.

## Tap the glass

One light tap on the prism starts one short reaction. It leaves the page and quota values in place.

| Time after recognition | Water | Octopus |
| --- | --- | --- |
| 0–120 ms | The waterline visibly kicks off its resting position. | The octopus tucks its arms and recoils slightly. |
| 120–380 ms | A smaller wave swings back. | The octopus turns about 120° toward the roomier side, then darts along its new heading when water is deep enough. |
| 380–700 ms | The wave decays back to the quota waterline. | It slows to its normal pace. In shallow water it turns near the floor with little travel. |

Start with a peak displacement of about 4 logical pixels on a well-filled tank. Limit it as depth decreases and keep the sprite inside the wet region. Use a fixed ripple direction in the first prototype. A single board-mounted IMU gives an impact signal, and the prototype does not need a location on the glass.

## Detecting a tap

1. Reuse the QMI8658 initialization and poll fresh accelerometer samples at the board's existing 250 Hz setting, about every 4 ms. Run sampling outside the LVGL task.
2. Track gravity with a slow low-pass filter. Use the magnitude of the difference between the current sample and that estimate to find a short impact after a quiet interval. Start with a 180 mg trigger and a 130 mg release threshold. Treat sustained movement as handling. Adjust the thresholds from measurements with the prism attached.
3. After a recognized tap, suppress repeat triggers for an initial **350 ms** and require a quiet interval before rearming. Coalesce pending events so tapping repeatedly cannot queue a backlog of reactions.
4. Pass a tap event to the existing LVGL animation loop. Add a decaying offset to the surface, then recoil, turn, and swim with a short burst of speed. Repaint the surface band covering both the previous and current wave extents and invalidate the sprite's old and new positions.

## On-device results

The first board passed factory flash backup verification, the color and tap reaction checks, and a live ZenMux sync through CH343P provisioning. The encrypted-storage build adds a save option and BOOT-based reconfiguration. A full power-cycle reconnection test is still open. [Acceptance checklist](../hardware/supported-boards.md#on-device-acceptance-checklist)

For further tap calibration, capture quiet idle, light taps, slow tilts, desk placement, and cable movement with the prism attached. Aim for one reaction per tap and at least 18 detections in 20 light taps. Check the animation at 100%, 50%, 10%, and 0%. The target is a visible response within 80 ms and a return to idle in about 700 ms.
