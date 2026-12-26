# ZenGadget firmware

ZenGadget uses LVGL 9.5.0 for the touchscreen dashboard and the 1.3-C prism aquarium. Offline builds use mock data and can be built without a board or emulator.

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
board=lcd-2.8c  # or amoled-1.75c, amoled-1.75b, amoled-1.8-v2, amoled-2.16, lcd-1.3c
idf.py -B "build/$board-live" \
  -D "SDKCONFIG=$PWD/build/$board-live/sdkconfig" \
  -D "ZENGADGET_BOARD=$board" -D ZENGADGET_USB_LIVE=ON build
```

Install the partition table when switching to a profile that needs a different layout. Use `flash` for a full update, or follow the [1.3-C app and partition update](#13-c-prism-aquarium) to preserve its factory bootloader. When the layout and HMAC slot already match, use `app-flash` to preserve the saved configuration.

Use the [USB Wi-Fi setup guide](wifi-setup.md) to find the serial port, activate Python, and enter `USB SETUP`. For a live build without encrypted storage, use `python provision_usb_live.py PORT` at the guide's provisioning step. The script sends credentials and the host's current time over USB. This mode keeps credentials in RAM and requires provisioning again after a reboot.

The touchscreen dashboard refreshes its three pages after setup and then once per minute. The aquarium appears when a 5-hour quota is available. Tap the status label to refresh sooner. Each cycle makes up to five read-only GETs to `https://zenmux.dev` for subscription detail, PayGo balance, cost, and two daily usage queries. Requests use TLS certificate and hostname validation with redirects disabled. The [1.3-C](#13-c-prism-aquarium) reads subscription detail only. Refreshes do not overlap. Cost and usage require a personal Management API Key.

- **Account:** USD PayGo balance and metered/fallback charges for the requested billing date. A null charge total displays as `--`.
- **Requests:** Reported calls across the 24 hourly slots ending at the newest report. Gaps remain unknown, not zero; the total covers only reported hours. The board selects the current and previous query dates from its UTC clock; ZenMux's billing time zone is not assumed.
- **Errors:** `PARTIAL` shows whichever data arrived. `STALE` keeps the previous snapshot when a refresh returns no usable data.
- **Setup and reset diagnostics:** `SETUP FAILED` means USB or Wi-Fi initialization failed. Check the serial log, then restart and provision again. This is separate from ordinary disconnects, which the firmware retries. The startup log reports `Reset reason: <name> (<code>)`; capture it with host timestamps if investigating an unexpected reset. These diagnostics do not include credentials.

The live firmware sets cJSON's allocator before starting the network worker. Response trees use PSRAM without falling back to internal RAM, leaving internal memory available for Wi-Fi. If a tree cannot be allocated, that response is treated as a failed read.

The AMOLED boards show the battery percentage from the onboard AXP2101 on all three pages, including offline mode. The round boards use a vertical meter at the right edge; the 1.8 V2 and 2.16 use a compact horizontal meter to the right of the title. The meter turns red at 20% or below, and a lightning bolt means the battery is actively charging. The meter is hidden when no battery reading is available, including when no battery is installed.

On the 1.8 V2, the QMI8658's X axis determines which way is up in portrait, independent of how the board was held at boot. Holding it upside down for about half a second rotates the whole dashboard and touch coordinates by 180°. Laying it flat or turning it sideways leaves the current orientation unchanged. It does not rotate during a touch gesture.

On the square 2.16, the whole dashboard and touch can rotate to 0°, 90°, 180°, or 270°. The orientation follows the gravity axis mapping in Waveshare's example. Hold the chosen edge up for about half a second. Laying the board flat, holding it diagonally, or touching the screen does not trigger a switch. Four-way rotation and touch passed on-device testing, and the live profile confirmed an encrypted save and a successful ZenMux sync.

For a rotation diagnostic build on either board, add `-D ZENGADGET_ROTATION_DIAGNOSTICS=ON` to log the measured acceleration and orientation decision about once per second. The default logs only orientation changes.

The round 1.75C, 1.75-B, and 2.8C support experimental 12-position rotation. Add `-D ZENGADGET_ROUND_AUTO_ROTATION=ON` to the board's offline or live build. Hold the board at a steady angle for about 0.6 seconds. The dashboard snaps to 30° steps, with 3° of hysteresis past the midpoint between steps. Laying the board flat or touching the screen holds the current orientation.

LVGL draws into a logical framebuffer in PSRAM. Only the updated region is rotated, and touch is mapped back to logical coordinates. The AMOLED boards share the QSPI strip transfer path. The 2.8C renders into the hidden RGB framebuffer and swaps at a frame boundary. Add `-D ZENGADGET_ROTATION_DIAGNOSTICS=ON` for refresh timings and the accelerometer readings at each orientation change.

### Remember live configuration (opt-in)

For any supported board, use a **fresh build directory and SDKCONFIG**. Add `-D ZENGADGET_REMEMBER_CONFIG=ON` and `-D ZENGADGET_HMAC_KEY_ID=0` to the live build command, replacing `0` with an eFuse key slot (0–5) you have verified is unused on that specific board.

Install the partition table for the encrypted-storage build on the first update so the dedicated `live_cfg` partition is present. A full `flash` installs it, or use the board-specific instructions below for the 1.3-C. Keep the same slot number when updating the firmware. The slot holds a device-generated HMAC key.

1. At `USB SETUP`, run `python provision_usb_live.py --init-storage PORT` once and confirm with `INITIALIZE`. This **irreversibly programs one eFuse key block** if it is unused. The board refuses to overwrite an occupied slot with another purpose. Neither flashing by itself nor starting the board programs an eFuse.
2. Run `python provision_usb_live.py --remember PORT`. Enter the credentials as usual. The board saves the new profile only after joining Wi-Fi and validating the subscription quota over HTTPS. Wait for the script to confirm the encrypted save. Failed validation leaves the previous profile intact.
3. Cold boot the board without USB. It automatically loads the saved profile, connects to Wi-Fi, and uses SNTP (`pool.ntp.org`, UDP 123) when the clock is unset. If it cannot establish a usable time, it retries without sending credentials to the API. HTTPS certificate and hostname checks remain enabled.

To change networks, follow the [USB Wi-Fi setup guide](wifi-setup.md). To remove the saved profile, enter the same setup mode and run `python provision_usb_live.py --forget PORT`. This erases the configuration partition and leaves the eFuse key programmed.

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
board=lcd-2.8c  # or amoled-1.75c, amoled-1.75b, amoled-1.8-v2, amoled-2.16, lcd-1.3c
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
| `lcd-1.3c` | Waveshare ESP32-S3-LCD-1.3-C prism kit (ST7789V2, SKU 30559) | `esp32s3` | 16 MB |

The 1.75-B and 1.75C images are not interchangeable: their display and touch reset pins differ, and they use separate Waveshare BSPs.
The 1.8 profile targets the board labeled **1.8 inch AMOLED V2**. The V1 SH8601 / FT3168 combination is not validated by this profile.

Keep a separate build directory and generated `sdkconfig` for each profile. If you previously built the log-only baseline, move its generated `sdkconfig` aside once so the build can apply the new PSRAM and LVGL defaults. Build the profiles sequentially: their dependency locks are separate, but they share the `managed_components` download directory.

The application image is `build/<profile>/zengadget.bin`. To flash and monitor, use the same profile and configuration arguments with `-p PORT reconfigure flash monitor`. See the [hardware checklist](../hardware/supported-boards.md#on-device-acceptance-checklist) for verified behavior and remaining on-device checks.

The AMOLED boards share the AXP2101 monitor. The round boards use Waveshare BSP 3.0.1 for the 1.75C and 3.0.2 for the 1.75-B. The 1.8 V2 and 2.16 use BSP 2.0.3 and 2.0.2, respectively, to initialize panel and touch. They share the SPI LVGL port and QMI8658 rotation worker. The 2.8C uses the ST7701 initialization values and RGB timings from Waveshare, with Espressif's GT911 driver and LVGL adapter.

### 1.3-C prism aquarium

The `lcd-1.3c` profile is a 240 × 240 quota aquarium using the 2.8C Day palette. Tap the assembled prism lightly to trigger a ripple and an octopus reaction. Press and release BOOT while the offline app runs to cycle through 68%, 100%, 50%, 10%, and 0% mock quota. An accepted tap logs its peak acceleration on the CH343P serial port at 115200 baud. [Design and calibration plan](../docs/prism-aquarium-design.md)

The live build reads `subscription/detail` from `zenmux.dev` once per minute. Press and release BOOT to refresh sooner. When the screen shows `USB SETUP`, run `python provision_usb_live.py PORT` using the CH343P serial port. The Key comes from `ZENMUX_PLATFORM_KEY` in the provisioning terminal. In the RAM-only build, provisioning is required again after a reboot.

The [encrypted-storage build](#remember-live-configuration-opt-in) adds a 24 KiB `live_cfg` partition at `0x400000` after the factory partitions. Initialize storage once, then provision with `--remember`. To change Wi-Fi later, hold BOOT for at least 1.2 seconds while the app is running, then release it. Wait for the board to reboot into `USB SETUP`.

On a factory unit, back up and verify the full 16 MB flash before the first write. On the tested partition layout, the only app slot is `app0` at `0x10000` (3 MiB). For the first encrypted-storage install, write the generated partition table at `0x8000` and app at `0x10000` to preserve the factory bootloader and data partitions. Subsequent firmware updates with the same partition table only need the app slot. Use 230400 baud if the bridge is unstable at higher rates.

## Vendor demo baseline

Keep vendor code outside the repository. To reproduce the compile check, run `idf.py -D IDF_TARGET=esp32s3 build` from each example directory with ESP-IDF v5.5.6 active.

Both examples built without source changes on December 13, 2026. No images were flashed.

| Board | Source revision | Example | LVGL | Build notes |
| --- | --- | --- | --- | --- |
| 2.8C | [Waveshare demo archive](https://files.waveshare.com/wiki/ESP32-S3-Touch-LCD-2.8C/ESP32-S3-Touch-LCD-2.8C-Demo.zip), SHA-256 `f93eff03664f7dded6f91f9c362fda0d7c870991b4fa99ccbcfdd3e57ce39cf5` | `ESP-IDF/ESP32-S3-Touch-LCD-2.8C-Test` | 8.2.0 (bundled) | Non-blocking duplicate Bluetooth Kconfig symbols and LVGL benchmark function-pointer cast warnings. |
| 1.75C | [Waveshare repository](https://github.com/waveshareteam/ESP32-S3-Touch-AMOLED-1.75C) at `c2f5ee1bc721417e126f26630eef7ad45d19d56c` | `examples/esp-idf/02_lvgl_demo_v9` | 9.5.0 (registry) | Resolved `waveshare/esp32_s3_touch_amoled_1_75c` to 3.0.1; non-blocking CMake deprecation and LVGL conflicting IRAM section attribute warnings. |

These demos are hardware references and bring-up images, not separate ZenGadget UIs.
