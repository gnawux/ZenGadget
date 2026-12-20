# ZenGadget firmware

The offline dashboard uses one LVGL 9.5.0 UI for both round displays. It has no Wi-Fi or provider API integration and does not read credentials. No board or emulator is needed to build it.

## Offline Demo

- **Quota:** An animated aquarium shows the 5-hour remaining quota alongside the natural-reset countdown and 7-day remaining quota. The octopus swims slowly, turns at the edges, and settles near the bottom when the tank is nearly dry. The countdown never triggers a reset.
- **Account:** PayGo balance and today's charges.
- **Requests:** The last 24 hours in twelve 2-hour buckets, with a total and peak. A zero-usage window is distinct from missing data.

The dashboard starts on Quota. Swipe left or right between the three pages; it does not auto-advance or wrap. Tap the `MOCK` label on any page to cycle through normal, low weekly quota, window not started, stale, nearly empty, and missing data. Stale values remain visible and marked, but their countdown is hidden.

The 2.8C LCD defaults to the Day palette: pale blue sky, navy text, deeper ocean-blue water, and a coral-pink octopus. The AMOLED boards use the dark palette. Both palettes apply in offline and live modes. The aquarium keeps the two-line quota title and ZenMux logo above the water even at full quota.

All three pages pair a two-line heading with the ZenMux mark on its left. The mark is embedded from [`logo_dark.png`](../resources/ZenMux%20brand/PNG/logo_dark.png) as an 88 × 88 LVGL A4 image and tinted to match the heading in each palette.

## Desktop Simulator

Build any firmware profile once to download LVGL. Then, from the repository root with a native C compiler, CMake, SDL2, libcurl, and json-c installed:

```sh
cmake -S firmware/simulator -B firmware/build/simulator
cmake --build firmware/build/simulator --parallel
open -n firmware/build/simulator/zengadget_simulator.app --args lcd-2.8c
```

Use `amoled-1.75c` or `amoled-1.75b` for the 466 × 466 round layout, `amoled-1.8-v2` for 368 × 448 portrait, or `amoled-2.16` for 480 × 480 square AMOLED. On systems without macOS app bundles, run the `zengadget_simulator` executable with the same argument. Drag the mouse horizontally to swipe, and click `MOCK` to change the scenario. This runs the same dashboard code natively, not the ESP32 firmware image, so it does not validate the board's display, touch, or IMU drivers.

### Live ZenMux data (desktop only)

Run the executable directly from a shell that already exports `ZENMUX_PLATFORM_KEY`, so it inherits the variable without putting it in command arguments:

```sh
firmware/build/simulator/zengadget_simulator.app/Contents/MacOS/zengadget_simulator lcd-2.8c --live
```

Click `ZenMux: Tap to sync` for the first read. Click the top label again to refresh; there is no automatic polling. The simulator sends authenticated GETs only to `https://zenmux.dev`, does not follow redirects, and does not log or store the key or responses. Default ESP32 builds still use mock data only.

The trend uses the last 24 hourly slots ending at the newest report found across the host's current and previous date queries. Gaps remain unknown, and the sum covers only reported hours. Billing time-zone boundaries are not assumed. A null charge total displays as `--`. `PARTIAL` means one or more reads failed; `STALE` retains the previous snapshot when the refresh fails completely.

### Live ZenMux aquarium over Wi-Fi

From the repository root, build the opt-in profile with ESP-IDF v5.5.6 active:

```sh
cd firmware
board=lcd-2.8c  # or amoled-1.75c, amoled-1.75b, amoled-1.8-v2, amoled-2.16
idf.py -B "build/$board-live" \
  -D "SDKCONFIG=$PWD/build/$board-live/sdkconfig" \
  -D "ZENGADGET_BOARD=$board" -D ZENGADGET_USB_LIVE=ON build
```

Use a full `flash` when installing a profile that changes the board's partition table, including the initial encrypted-storage install. When the partition table already on the board matches the new build and the HMAC key slot is the same, use `app-flash` to preserve the saved configuration. For initial USB setup, connect the board directly over USB and wait for `USB SETUP`. Close any serial monitor before using the physical port. In an interactive terminal that already exports `ZENMUX_PLATFORM_KEY`, run from `firmware/` with the board's USB port:

```sh
python provision_usb_live.py /dev/cu.usbmodem2101
```

If that terminal already uses the ESP-IDF Python virtual environment, do not reactivate it when switching boards. For USB setup alone, check that the current Python can load pySerial with `python -c 'import serial'`.

Enter the 2.4 GHz WPA2 hotspot name and password at the prompts. The password is hidden. The script sends the credentials and the host's current time over USB, so set the host clock correctly. By default, credentials stay in board RAM and a reboot requires provisioning again. Once provisioned, the board can run on battery without USB.

The board refreshes all three pages immediately and then once per minute. The Quota aquarium uses the real 5-hour remaining quota and stays hidden until a quota is available. The status label shows `ZenMux: Syncing` during a refresh; tap `ZenMux: Refresh` to refresh sooner. Refreshes do not overlap. Each cycle makes up to five read-only GETs to `https://zenmux.dev` with TLS certificate and hostname validation and no redirects: subscription detail, PayGo balance, cost, and two daily usage queries. Cost and usage require a personal Management API Key.

- **Account:** USD PayGo balance and metered/fallback charges for the requested billing date. A null charge total displays as `--`.
- **Requests:** Reported calls across the 24 hourly slots ending at the newest report. Gaps remain unknown, not zero; the total covers only reported hours. The board selects the current and previous query dates from its UTC clock; ZenMux's billing time zone is not assumed.
- **Errors:** `PARTIAL` shows whichever data arrived. `STALE` keeps the previous snapshot when a refresh returns no usable data.
- **Setup and reset diagnostics:** `SETUP FAILED` means USB or Wi-Fi initialization failed. Check the serial log, then restart and provision again. This is separate from ordinary disconnects, which the firmware retries. The startup log reports `Reset reason: <name> (<code>)`; capture it with host timestamps if investigating an unexpected reset. These diagnostics do not include credentials.

The live firmware sets cJSON's allocator before starting the network worker. Response trees use PSRAM without falling back to internal RAM, leaving internal memory available for Wi-Fi. If a tree cannot be allocated, that response is treated as a failed read.

The AMOLED boards show the battery percentage from the onboard AXP2101 on all three pages, including offline mode. The round boards use a vertical meter at the right edge; the 1.8 V2 and 2.16 use a compact horizontal meter to the right of the title. The meter turns red at 20% or below, and a lightning bolt means the battery is actively charging. The meter is hidden when no battery reading is available, including when no battery is installed.

On the 1.8 V2, the QMI8658's X axis determines which way is up in portrait, independent of how the board was held at boot. Holding it upside down for about half a second rotates the whole dashboard and touch coordinates by 180°. Laying it flat or turning it sideways leaves the current orientation unchanged. It does not rotate during a touch gesture.

On the square 2.16, the whole dashboard and touch can rotate to 0°, 90°, 180°, or 270°. The orientation follows the gravity axis mapping in Waveshare's example. Hold the chosen edge up for about half a second. Laying the board flat, holding it diagonally, or touching the screen does not trigger a switch. Four-way rotation and touch passed on-device testing, and the live profile confirmed an encrypted save and a successful ZenMux sync.

For a rotation diagnostic build on either board, add `-D ZENGADGET_ROTATION_DIAGNOSTICS=ON` to log the measured acceleration and orientation decision about once per second. The default logs only orientation changes.

On the round 1.75C, `-D ZENGADGET_ROUND_AUTO_ROTATION=ON` is an experimental option. The dashboard snaps to 12 clock positions, one every 30°. Hold the board at a steady angle for about 0.6 seconds. The tilt must pass the midpoint between adjacent positions by another 3° before the display switches. Keeping the board nearly flat or touching the screen holds the current orientation. LVGL draws into a logical framebuffer in PSRAM. The display driver rotates the updated region for the panel and maps touch back to the logical coordinates. The standard 1.75C profile leaves this experiment disabled. Adding `-D ZENGADGET_ROTATION_DIAGNOSTICS=ON` logs LVGL refresh timings for the experiment.

### Remember live configuration (opt-in)

For any supported board, use a **fresh build directory and SDKCONFIG**. Add `-D ZENGADGET_REMEMBER_CONFIG=ON` and `-D ZENGADGET_HMAC_KEY_ID=0` to the live build command, replacing `0` with an eFuse key slot (0–5) you have verified is unused on that specific board.

Use a full `flash` for the initial install so the dedicated `live_cfg` partition is present. Keep the same slot number when updating the firmware. The listed slot is for a device-generated HMAC key, not the ZenMux API Key.

1. At `USB SETUP`, run `python provision_usb_live.py --init-storage PORT` once and confirm with `INITIALIZE`. This **irreversibly programs one eFuse key block** if it is unused. The board refuses to overwrite an occupied slot with another purpose. Neither flashing by itself nor starting the board programs an eFuse.
2. Run `python provision_usb_live.py --remember PORT`. Enter the credentials as usual. The board saves the new profile only after joining Wi-Fi and validating the subscription quota over HTTPS. Wait for the script to confirm the encrypted save. Failed validation leaves the previous profile intact.
3. Cold boot the board without USB. It automatically loads the saved profile, connects to Wi-Fi, and uses SNTP (`pool.ntp.org`, UDP 123) when the clock is unset. If it cannot establish a usable time, it retries without sending credentials to the API. HTTPS certificate and hostname checks remain enabled.

#### Change the saved Wi-Fi network

1. Keep the board connected by USB. On the 1.75C tested here, opening the physical serial port could reboot the board and exit setup. On that board, or if you see the same behavior on another board, start the relay from `firmware/` before touching the screen. Substitute your physical port for the example below.

   ```sh
   python monitor_usb_live.py /dev/cu.usbmodem2101 "build/usb-setup-$(date +%Y%m%d-%H%M%S).log"
   ```

2. Long-press the status text at the top of any page, including `OFFLINE: RETRY`, until the board restarts and displays `USB SETUP`.
3. In another interactive terminal with `ZENMUX_PLATFORM_KEY` exported, run `python provision_usb_live.py --remember PORT`. For `PORT`, use the `Provisioning relay` path printed in step 1 if you started the relay. Otherwise use the physical USB port. Enter the new 2.4 GHz Wi-Fi name and password and wait for `Configuration saved in encrypted storage`.

If the relay is open, keep it running through setup and use its printed path for every retry. To remove the saved profile, enter the same setup mode and run `python provision_usb_live.py --forget PORT`. This erases the configuration partition and leaves the eFuse key programmed.

The password, SSID and API Key are encrypted together in NVS using keys derived from the protected eFuse HMAC key. They never go in source files, build images, or diagnostic logs. This protects against reading the external flash alone; it does not protect against someone who can run modified firmware or inspect live memory through an open debug interface.

### Opt-in live crash capture

For a diagnostic build, add `-D ZENGADGET_USB_DIAGNOSTICS=ON` to the live build and use a separate build directory and `SDKCONFIG`. Each completed request emits a short `RESPONSE` record containing the HTTP status, transport result, and buffered byte count. Optional `SHAPE` records carry a bounded, redacted preview before parsing. They keep only recognized JSON field names and structural markers, not raw bodies, scalar values, headers, or credentials. The default live build leaves this logging off.

- `HTTP_TRANSPORT` includes the connection error, socket errno, and TLS diagnostics; the client is closed before the next endpoint. `HTTP_STATUS` means transport succeeded but the status was not 200.
- `JSON_DEPTH_LIMIT` means the live firmware rejected more than 32 levels of nesting before invoking cJSON. `JSON_PARSE_FAILED` means cJSON did not produce a tree (for example, invalid JSON or allocation failure). `JSON_SCHEMA` is a parsed body whose ZenMux envelope was rejected.
- `HEAP` reports total free bytes and the largest contiguous free block in byte-addressable internal RAM. `AFTER_HTTP` samples after the HTTP call returns; `WITH_TREE` and `AFTER_FREE` sample on either side of freeing the parsed data. Both tree samples are written after release so logging does not hold the tree live.
- `SYNC_BASELINE` reports total free bytes and the largest free block in internal RAM and PSRAM once per round, before Wi-Fi connection checks and HTTP allocations. The round number restarts at boot. Compare `wifi_up=1` samples after the first refresh, preferably using automatic refreshes on the same page. A sustained drop in total free bytes calls for leak investigation; a shrinking largest block with steady totals suggests fragmentation.
- `WORKER_STACK_MIN` reports the minimum free space on the network task's stack in bytes. `SNAPSHOT_PUBLISH`, `UI_APPLY_BEGIN`, and `UI_APPLY_DONE` help distinguish network work from applying data to the dashboard. `WRITE_DROPPED` means a diagnostic record could not be queued.

On macOS or Linux, start the monitor **before** provisioning, with a new log path inside the ignored `build/` directory:

```sh
python monitor_usb_live.py /dev/cu.usbmodem2101 build/live-crash.log
```

Pass the printed relay port to `provision_usb_live.py` in another terminal. Do not open the physical port again: opening it can itself reset the board. The monitor timestamps selected panic messages, including the `ESP_ERROR_CHECK` error code and call address when present, and backtrace addresses without saving the register dump or provisioning traffic. Keep the matching `zengadget.elf`; use `xtensa-esp32s3-elf-addr2line -pfiaC -e build/<diagnostic-profile>/zengadget.elf <PC>` on the PC (first address) of each backtrace pair.

## Build

Use ESP-IDF **v5.5.6**. From the repository root, with that environment active:

```sh
cd firmware
board=lcd-2.8c  # or amoled-1.75c, amoled-1.75b, amoled-1.8-v2, amoled-2.16
idf.py -B "build/$board" \
  -D "SDKCONFIG=$PWD/build/$board/sdkconfig" \
  -D "ZENGADGET_BOARD=$board" reconfigure build
```

| Profile | Board | Target | Flash |
| --- | --- | --- | --- |
| `lcd-2.8c` | Waveshare ESP32-S3-Touch-LCD-2.8C | `esp32s3` | 16 MB |
| `amoled-1.75c` | Waveshare ESP32-S3-Touch-AMOLED-1.75C | `esp32s3` | 32 MB |
| `amoled-1.75b` | Waveshare ESP32-S3-Touch-AMOLED-1.75-B | `esp32s3` | 16 MB |
| `amoled-1.8-v2` | Waveshare ESP32-S3-Touch-AMOLED-1.8 V2 (CO5300 / CST820) | `esp32s3` | 16 MB |
| `amoled-2.16` | Waveshare ESP32-S3-Touch-AMOLED-2.16 (CO5300 / CST9220) | `esp32s3` | 16 MB |

The 1.75-B and 1.75C images are not interchangeable: their display and touch reset pins differ, and they use separate Waveshare BSPs.
The 1.8 profile targets the board labeled **1.8 inch AMOLED V2**. The V1 SH8601 / FT3168 combination is not validated by this profile.

Keep a separate build directory and generated `sdkconfig` for each profile. If you previously built the log-only baseline, move its generated `sdkconfig` aside once so the build can apply the new PSRAM and LVGL defaults. Build the profiles sequentially: their dependency locks are separate, but they share the `managed_components` download directory.

The application image is `build/<profile>/zengadget.bin`. To flash and monitor, use the same profile and configuration arguments with `-p PORT reconfigure flash monitor`. See the [hardware checklist](../hardware/supported-boards.md#on-device-acceptance-checklist) for verified behavior and remaining on-device checks.

The AMOLED boards share the AXP2101 monitor. The round boards use Waveshare BSP 3.0.1 for the 1.75C and 3.0.2 for the 1.75-B. The 1.8 V2 and 2.16 use BSP 2.0.3 and 2.0.2, respectively, to initialize panel and touch. They share the SPI LVGL port and QMI8658 rotation worker. The 2.8C uses the ST7701 initialization values and RGB timings from Waveshare, with Espressif's GT911 driver and LVGL adapter.

## Vendor demo baseline

Keep vendor code outside the repository. To reproduce the compile check, run `idf.py -D IDF_TARGET=esp32s3 build` from each example directory with ESP-IDF v5.5.6 active.

Both examples built without source changes on December 13, 2026. No images were flashed.

| Board | Source revision | Example | LVGL | Build notes |
| --- | --- | --- | --- | --- |
| 2.8C | [Waveshare demo archive](https://files.waveshare.com/wiki/ESP32-S3-Touch-LCD-2.8C/ESP32-S3-Touch-LCD-2.8C-Demo.zip), SHA-256 `f93eff03664f7dded6f91f9c362fda0d7c870991b4fa99ccbcfdd3e57ce39cf5` | `ESP-IDF/ESP32-S3-Touch-LCD-2.8C-Test` | 8.2.0 (bundled) | Non-blocking duplicate Bluetooth Kconfig symbols and LVGL benchmark function-pointer cast warnings. |
| 1.75C | [Waveshare repository](https://github.com/waveshareteam/ESP32-S3-Touch-AMOLED-1.75C) at `c2f5ee1bc721417e126f26630eef7ad45d19d56c` | `examples/esp-idf/02_lvgl_demo_v9` | 9.5.0 (registry) | Resolved `waveshare/esp32_s3_touch_amoled_1_75c` to 3.0.1; non-blocking CMake deprecation and LVGL conflicting IRAM section attribute warnings. |

These demos are hardware references and bring-up images, not separate ZenGadget UIs.
