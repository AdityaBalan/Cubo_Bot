# CuboBot firmware — startup animation integration

This folder contains the supplied firmware plus a one-shot startup sequence.

## Startup sequence
1. Original Experiment 626 boot-screen bitmap (1.5 s)
2. Non-blocking glitch transition (1.0 s; refreshed every 75 ms)
3. ONLINE screen frame appears; `EXPERIMENT 626:` (including the colon) reveals one character at a time (140 ms per character)
4. After the identifier completes, `ONLINE` appears underneath in one step
5. Completed ONLINE screen holds for 1.8 s, then the existing behaviour FSM starts and displays Happy

The startup controller uses `millis()`; it does not use `delay()`. The behaviour FSM is deliberately not started until the startup animation completes, so its Happy frame cannot overwrite the boot/glitch/ONLINE sequence.

## Files added
- `StartupAnimation.h/.cpp` — startup scene controller
- `StartupBitmaps.h` — the two supplied 128×64, 1024-byte bitmaps stored in PROGMEM

## Files modified
- `CuboBot_Firmware.ino` — startup gating before normal input/FSM processing
- `Display.h/.cpp` — bitmap and glitch rendering methods

All original behaviour, touch, ADXL345, and expression files were retained from the uploaded firmware ZIP.

## Test
Open `CuboBot_Firmware.ino` in Arduino IDE with the same ESP8266 board package and U8g2 library used for the existing firmware. Compile and flash. Expected sequence is boot image → glitch → ONLINE image → Happy, then the existing touch/accelerometer behaviours.

The supplied ONLINE bitmap is preserved. The renderer masks only the tight glyph regions (not the surrounding frame lines), restores the original title bitmap pixels in 15 character-sized steps, and reveals the complete `ONLINE` line in one operation; the lower `ONLINE` line is restored as a single unit after the upper identifier finishes. The reveal is non-blocking and uses `millis()`.


## Touch interaction update

The TTP223 now reports both debounced press and release edges.

- **Short tap:** a left wink is triggered on release. This intentionally waits until release so the firmware can distinguish a tap from a hold.
- **Long press:** after `LONG_PRESS_THRESHOLD_MS` (650 ms), Cubo plays `PURR_1` → `PURR_2` → `PURR_3`. `PURR_3` remains displayed while the sensor stays touched.
- **Release after a long press:** Cubo plays `PURR_1` briefly, then returns to `HAPPY`.
- The existing `t` serial command remains an immediate simulated tap/wake command.
- Touch is suppressed during knockout, recovery, and the wake sequence, as before. A held touch also suppresses idle sleep and blinking until released.

The three new 128×64 PROGMEM bitmaps are appended to `Expressions.cpp`; the existing expression enum values and assets retain their original order.


## Runtime charging reminder (advisory)
- Starts after 5 hours from power-on, then repeats every 30 minutes.
- Displays Battery 1, Battery 2, Battery 3 for one second each (3 seconds total).
- Uses `millis()`; no delays, ADC reads, extra sensors, or periodic background polling.
- The BehaviourFSM and AnimationController continue running. During the 3-second overlay, Display defers their OLED writes and restores the latest expression when the reminder ends.
- Timer resets on power cycle. This is a runtime-based reminder, not actual battery-state measurement.
