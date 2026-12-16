# TODO: Diagnose 2.8C RGB LCD scanout jitter

**Status:** Deferred. The lower half of the screen previously shifted vertically during live sync. The shift was no longer visible in the follow-up test after surface updates were reduced during sync; the octopus kept swimming. The root cause has not been measured on-device.

## Static findings

- **Frame handoff:** The [board profile](../firmware/boards/lcd-2.8c/zengadget_board/board.c) uses the LVGL adapter's RGB `TRIPLE_PARTIAL` mode. The adapter draws dirty areas into a back buffer, submits it after the last LVGL flush, and waits for the RGB driver's frame-buffer-complete callback before reusing the previous scanout buffer. No obvious missing handoff was found in this path.
- **Scanout deadline:** The panel scans continuously, even without redraws. The driver alternates two 10-row internal bounce buffers and refills them from PSRAM in the GDMA completion ISR. At the configured 12 MHz pixel clock and current horizontal timing, the nominal interval during active scan is about 0.46 ms per buffer. Partial redraws reduce rendering and PSRAM writes, not the scanout data rate. A late refill or completion interrupt is a plausible cause of a vertical shift, but not a confirmed one.
- **Recovery:** ESP-IDF v5.5.6 compares the observed and expected GDMA completion counts at VSYNC and can restart transmission when completions are missing. This does not repair pixels already scanned out. Leave forced restart on every VSYNC disabled in the baseline.
- **Sync and rendering:** [HTTPS work](../firmware/main/usb_live.c) runs in a separate task and publishes snapshots through a queue. The [aquarium](../firmware/main/quota_aquarium.c) skips surface redraws during sync but keeps animating the octopus. If a returned snapshot changes quota availability or percentage, it can trigger a full aquarium redraw; treat that as a separate event from the network wait.

## Follow-up checklist

- [ ] Build a diagnostic-only image on the same ESP-IDF version. Count GDMA completions per frame at VSYNC, count restarts and their reasons, and track worst-case refill time. Capture ISR data with counters or timestamps only; aggregate and log from task context. Keep the pixel clock, bounce-buffer size, task affinity, and animation behavior unchanged for the baseline.
- [ ] On the physical 2.8C, compare idle animation, active sync, and the moment a snapshot is applied. Test both unchanged quota and a changed quota that repaints the aquarium. Correlate visible shifts with missed completions or recovery events; distinguish vertical shifts from animation stalls.
- [ ] If the shifts track missed refills, compare 10 versus 20 rows per bounce buffer as the only change. Record visible shifts, worst refill time, restart frequency, and internal RAM impact. If the counts stay normal through a visible shift, investigate frame handoff and redraw timing before changing clock speed or pinning tasks to cores.
