import argparse
import getpass
import os
import sys
import time
import warnings

import serial


def credentials():
    key = os.environ.get("ZENMUX_PLATFORM_KEY", "").encode("utf-8")
    if not 1 <= len(key) <= 256 or any(not 0x21 <= byte <= 0x7E for byte in key):
        raise SystemExit("Set a valid ZENMUX_PLATFORM_KEY in your terminal environment first.")
    if not sys.stdin.isatty():
        raise SystemExit("Run this command in your own interactive terminal.")
    ssid = input("Hotspot name (SSID): ").encode("utf-8")
    with warnings.catch_warnings():
        warnings.simplefilter("error", getpass.GetPassWarning)
        password = getpass.getpass("Hotspot password (hidden): ").encode("utf-8")
    if not 1 <= len(ssid) <= 32 or not 8 <= len(password) <= 63 or b"\0" in ssid + password:
        raise SystemExit("Expected a 1–32 byte hotspot name and an 8–63 byte WPA passphrase.")
    return ssid, password, key


def wait_for_board(port):
    deadline = time.monotonic() + 8
    next_probe = 0
    while time.monotonic() < deadline:
        now = time.monotonic()
        if now >= next_probe:
            port.write(b"\nZG1?\n")
            next_probe = now + 1
        if port.read_until(size=1024).strip() == b"ZG1 READY":
            return
    raise SystemExit("No USB setup response. Close the serial monitor and check for USB SETUP on the board.")


def wait_for_result(port):
    messages = {
        b"ZG1 CONNECTING": "Setup accepted. Connecting to the hotspot…",
        b"ZG1 WIFI_OK": "Wi-Fi connected. Reading the ZenMux dashboard over HTTPS…",
        b"ZG1 WIFI_FAILED": "Could not join the hotspot. Check 2.4 GHz, the network name and password.",
        b"ZG1 WIFI_START_FAILED": "The board could not start a Wi-Fi connection attempt.",
        b"ZG1 WIFI_NO_IP": "Joined the hotspot but did not get an IP address (DHCP timed out).",
        b"ZG1 WIFI_TIMEOUT": "Wi-Fi association timed out before the board joined the hotspot.",
        b"ZG1 TLS_OR_HTTP": "HTTPS request failed. Check hotspot Internet access and your Mac's clock.",
        b"ZG1 NO_QUOTA": "ZenMux did not return a readable subscription quota.",
        b"ZG1 RESPONSE_LIMIT": "A ZenMux response exceeded the device's size limit.",
    }
    wifi_reasons = {
        2: "Wi-Fi authentication timed out.",
        15: "Wi-Fi handshake timed out. Recheck the hotspot password and security mode.",
        201: "Board could not see the hotspot. Check the exact name and that 2.4 GHz is enabled.",
        202: "Hotspot authentication failed. Recheck the password and device access settings.",
        203: "Hotspot association failed. Check its device limit or allowlist.",
        204: "Wi-Fi handshake timed out. Recheck the hotspot password and security mode.",
        210: "No hotspot with compatible Wi-Fi security was found. Try WPA2 Personal.",
        211: "Hotspot security did not meet the WPA2 minimum.",
        212: "Hotspot signal was too weak.",
    }
    deadline = time.monotonic() + 90
    while time.monotonic() < deadline:
        line = port.read_until(size=1024).strip()
        if line in messages:
            print(messages[line], flush=True)
        elif line.startswith(b"ZG1 WIFI_REASON ") and len(line) <= 19 and line[16:].isdigit():
            reason = int(line[16:])
            description = wifi_reasons.get(reason, "The hotspot disconnected the board.")
            print(f"Wi-Fi reason {reason}: {description}", flush=True)
        elif line in (b"ZG1 HTTP 401", b"ZG1 HTTP 403"):
            print("ZenMux rejected the Platform Key or its permissions.", flush=True)
        elif line.startswith(b"ZG1 HTTP ") and line[-3:].isdigit() and len(line) == 12:
            print(f"ZenMux returned HTTP {line[-3:].decode('ascii')}.", flush=True)
        elif line in (b"ZG1 OK", b"ZG1 PARTIAL"):
            print("Live dashboard received." if line == b"ZG1 OK" else "Live dashboard received with some fields unavailable.")
            print("The board refreshes every minute. Tap the top label to refresh now.")
            return
        elif line in (b"ZG1 BAD_SETUP", b"ZG1 WIFI_INIT", b"ZG1 FAILED"):
            raise SystemExit("Setup or sync failed. Reboot the board before sending new credentials.")
    raise SystemExit("Timed out waiting for the first sync. Check the status at the top of the board.")


def main():
    parser = argparse.ArgumentParser(description="Temporarily provision ZenGadget over a directly attached USB cable.")
    parser.add_argument("port", help="Serial device for the 1.75C board")
    args = parser.parse_args()
    try:
        with serial.Serial(baudrate=115200, timeout=0.25, write_timeout=2, exclusive=True) as port:
            port.port = args.port
            port.dtr = False
            port.rts = False
            port.open()
            wait_for_board(port)
            fields = credentials()
            payload = f"ZG1 {int(time.time())} " + " ".join(field.hex() for field in fields) + "\n"
            port.write(payload.encode("ascii"))
            del payload, fields
            wait_for_result(port)
    except getpass.GetPassWarning:
        raise SystemExit("Could not disable password echo. Use a different terminal.") from None
    except (serial.SerialException, OSError):
        raise SystemExit("USB connection failed. Check the port, cable and other serial monitors.") from None
    except (KeyboardInterrupt, EOFError):
        raise SystemExit("Setup cancelled.") from None


if __name__ == "__main__":
    main()
