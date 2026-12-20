import argparse
import errno
import os
import pty
import re
import select
import time
import tty
from datetime import datetime

import serial


STATUS = re.compile(
    rb"ZG1 (?:READY|CONNECTING|WIFI_OK|WIFI_FAILED|WIFI_START_FAILED|WIFI_NO_IP|WIFI_TIMEOUT|WIFI_INIT|"
    rb"TLS_OR_HTTP|NO_QUOTA|RESPONSE_LIMIT|WIFI_REASON [0-9]+|HTTP [0-9]{3}|OK|PARTIAL|BAD_SETUP|FAILED|"
    rb"REMEMBER_READY|STORAGE_READY|STORAGE_ERROR|FORGOT|SAVED|NOT_SAVED|CLOCK_WAIT)"
)
ENDPOINT = rb"(?:subscription/detail|payg/balance|(?:cost|usage)\?type=(?:cost|usage)&query_dimension=BIZ_DT&query_time=[0-9]{8}(?:&bill_types=metered,fallbackMetered)?)"
PHASE = re.compile(
    rb"ZGDIAG (?:REQUEST|PARSED|HTTP_REQUEST_SETUP|HTTP_STATUS|RESPONSE_LIMIT|JSON_DEPTH_LIMIT|"
    rb"JSON_PARSE_FAILED|JSON_SCHEMA) " + ENDPOINT
)
RESPONSE = re.compile(rb"ZGDIAG RESPONSE " + ENDPOINT + rb" http=-?[0-9]+ err=-?[0-9]+ bytes=[0-9]+ overflow=[01]")
SHAPE = re.compile(
    rb"ZGDIAG SHAPE " + ENDPOINT + rb" part=[1-4] more=[01] tokens="
    rb'(?:[{}\[\]:,?]|"(?:\?|success|data|quota_5_hour|quota_7_day|remaining_flows|max_flows|resets_at|'
    rb'currency|total_credits|summary|totalCost|tokensByModel|bizTime|requestCounts)")*'
)
TRANSPORT = re.compile(
    rb"ZGDIAG HTTP_TRANSPORT " + ENDPOINT + rb" err=-?[0-9]+ errno=-?[0-9]+ tls=-?[0-9]+ tls_code=-?[0-9]+ tls_flags=[0-9a-f]+"
)
HEAP = re.compile(
    rb"ZGDIAG HEAP (?:AFTER_HTTP|WITH_TREE|AFTER_FREE) " + ENDPOINT + rb" free=[0-9]+ largest=[0-9]+"
)
SYNC_BASELINE = re.compile(
    rb"ZGDIAG SYNC_BASELINE round=[0-9]+ wifi_up=[01] internal_free=[0-9]+ internal_largest=[0-9]+"
    rb" psram_free=[0-9]+ psram_largest=[0-9]+"
)
LOCAL_PHASE = re.compile(rb"ZGDIAG (?:SNAPSHOT_PUBLISH|UI_APPLY_BEGIN|UI_APPLY_DONE|WORKER_STACK_MIN [0-9]+)")
WRITE_DROPPED = re.compile(rb"ZGDIAG WRITE_DROPPED$")
PANIC = re.compile(
    rb"Reset reason: [a-z-]+ \([0-9]+\)|rst:\s*0x[0-9a-f]+(?:\s*\([A-Z0-9_]+\))?|"
    rb"Guru Meditation Error: Core\s+[01] panicked \([A-Za-z0-9 _-]+\)|"
    rb"Backtrace:(?:\s+0x[0-9a-f]+:0x[0-9a-f]+)+(?:\s+\|<-CORRUPTED)?|"
    rb"abort\(\) was called at PC 0x[0-9a-f]+ on core [01]|"
    rb"ESP_ERROR_CHECK failed: esp_err_t 0x[0-9a-f]{1,8}\b"
    rb"(?: \((?:ESP_ERR_[A-Z0-9_]+|ESP_FAIL|UNKNOWN ERROR)\))?(?: at 0x[0-9a-f]{8}\b)?|"
    rb"assert failed: [a-zA-Z0-9_]+ [a-zA-Z0-9_./-]+:[0-9]+|"
    rb"Brownout detector was triggered|(?:Interrupt|Task) watchdog got triggered|"
    rb"A stack overflow in task [a-zA-Z0-9_-]+"
)


def capture(port, output):
    master, slave = pty.openpty()
    try:
        tty.setraw(slave)
        os.set_blocking(master, False)
        print(f"Provisioning relay: {os.ttyname(slave)}", flush=True)
        active_until = 0
        pending = b""
        discard = False
        while True:
            readable, _, _ = select.select([port.fileno(), master], [], [], 1)
            if master in readable:
                port.write(os.read(master, 4096))
                active_until = time.monotonic() + 100
            if port.fileno() not in readable:
                continue
            pending += port.read(4096)
            while b"\n" in pending:
                line, pending = pending.split(b"\n", 1)
                if discard:
                    discard = False
                    continue
                line = line.strip()
                if len(line) > 4096:
                    continue
                status = STATUS.fullmatch(line)
                panic = PANIC.search(line)
                match = (status or panic or PHASE.fullmatch(line) or RESPONSE.fullmatch(line)
                         or SHAPE.fullmatch(line) or TRANSPORT.fullmatch(line) or HEAP.fullmatch(line)
                         or SYNC_BASELINE.fullmatch(line) or LOCAL_PHASE.fullmatch(line) or WRITE_DROPPED.search(line))
                if match:
                    entry = f"{datetime.now().astimezone().isoformat(timespec='seconds')} {match.group().decode('ascii')}"
                    print(entry, file=output, flush=True)
                    if panic:
                        print(entry, flush=True)
                if status and time.monotonic() < active_until:
                    try:
                        os.write(master, line + b"\n")
                    except OSError as error:
                        if error.errno not in (errno.EAGAIN, errno.EIO):
                            raise
            if len(pending) > 4096:
                pending = b""
                discard = True
    finally:
        os.close(master)
        os.close(slave)


def main():
    parser = argparse.ArgumentParser(description="Capture filtered ZenGadget diagnostics and relay USB setup.")
    parser.add_argument("port", help="Physical USB serial port")
    parser.add_argument("log", help="New local log file (not overwritten)")
    args = parser.parse_args()
    port = serial.Serial(baudrate=115200, timeout=0, write_timeout=2, exclusive=True)
    port.port = args.port
    port.dtr = port.rts = False
    try:
        with os.fdopen(os.open(args.log, os.O_CREAT | os.O_EXCL | os.O_WRONLY, 0o600), "w") as output:
            port.open()
            try:
                capture(port, output)
            finally:
                port.close()
    except KeyboardInterrupt:
        pass


if __name__ == "__main__":
    main()
