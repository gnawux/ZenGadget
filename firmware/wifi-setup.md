# Configure Wi-Fi over USB on macOS

[简体中文](wifi-setup.zh-CN.md)

Use this guide to move a board running the [live firmware with encrypted storage](README.md#remember-live-configuration-opt-in) to a new Wi-Fi network. Have a USB data cable, the new 2.4 GHz WPA2 network name and password, and a terminal that exports `ZENMUX_PLATFORM_KEY`.

## 1. Find the board's serial port

Unplug the board's USB cable and run this command. Plug it into the Mac and run the same command again.

```sh
find /dev -maxdepth 1 \( -name 'cu.usbmodem*' -o -name 'cu.usbserial*' \) -print | sort
```

Use the path that appeared after plugging in the board. It may look like `/dev/cu.usbmodem2101`, and it can change after reconnecting. If several boards are connected, unplug and reconnect just the one you want to configure. If no new path appears, try another USB data cable or connect directly to the Mac.

## 2. Activate the Python environment

Open a terminal, go to the repository's `firmware` directory, and activate the ESP-IDF v5.5.6 environment. Adjust the checkout path if needed.

```sh
cd "$HOME/Documents/Workspace/ZenGadget/firmware"
source "$HOME/.espressif/tools/activate_idf_v5.5.6.sh"
python -c 'import serial'
```

The activation script comes with the ESP-IDF installation. If this terminal already uses the ESP-IDF environment and the import succeeds, skip the `source` command. Activate the environment in each new terminal used below.

## 3. Start the USB relay, then enter setup

Close any serial monitor. In the first terminal, replace the example path with the port from step 1 and start the relay.

```sh
board_port=/dev/cu.usbmodem2101
mkdir -p build
python monitor_usb_live.py "$board_port" "build/usb-setup-$(date +%Y%m%d-%H%M%S).log"
```

Keep this terminal running. The monitor prints `Provisioning relay:` followed by a path such as `/dev/ttys004`. Opening the physical port can reboot the 1.75C and return it to the old Wi-Fi profile. Opening the relay first lets you enter setup after that reset and keep the physical port open.

Once the screen has settled, long-press the status text at the top of any page, including `OFFLINE: RETRY`. On the 1.3-C prism board, hold BOOT for at least 1.2 seconds while the app is running, then release it. Wait for the board to restart and display `USB SETUP`. If it already shows `USB SETUP` after the relay opened, continue to the next step.

## 4. Save the new network

In a second terminal, repeat step 2 and make sure this terminal already exports `ZENMUX_PLATFORM_KEY`. Replace the example path below with the relay path printed in step 3.

For a first-time encrypted setup, complete the [one-time storage initialization](README.md#remember-live-configuration-opt-in) before running `--remember`.

```sh
python provision_usb_live.py --remember /dev/ttys004
```

Enter the Wi-Fi name and password when prompted. The script calls the name `Hotspot name (SSID)` even for a regular Wi-Fi network. It hides the password and reads the Key from the environment.

Wait for `Configuration saved in encrypted storage`. The board saves the new profile after joining Wi-Fi and validating the ZenMux quota. You can then stop the relay with Ctrl-C and unplug USB. The next time you power the board, it connects using the saved profile.

## If setup fails

- **`No USB setup response`**. Check that the display says `USB SETUP`, the first terminal is still running the relay, and the second terminal is using the path the relay printed. If you reopened the physical port or restarted the relay, check the screen again and re-enter setup if needed.
- **`USB connection failed`**. Check the cable and compare the device list again. Close any other program using the physical port before starting the relay.
- **Wi-Fi or ZenMux validation failed**. Check the Wi-Fi name, password, 2.4 GHz band, and internet access. If ZenMux rejects the request with 401 or 403, check the Platform Key in the provisioning terminal. A failed validation leaves the last saved profile in place. Return to `USB SETUP` before retrying.
- **`Encrypted storage is unavailable`**. Check that the board is running the live build with encrypted storage and that storage was initialized. See the [one-time storage setup](README.md#remember-live-configuration-opt-in) for a new board. A board with initialized storage only needs `--remember` when changing networks.
