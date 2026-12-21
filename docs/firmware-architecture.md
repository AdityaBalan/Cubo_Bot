# Firmware architecture

## Runtime model

Cubo's firmware is organised as small cooperating modules. The main sketch owns initialization and the non-blocking application loop. Time-based behaviour uses `millis()` rather than long blocking delays so touch, motion and display updates can continue to be serviced.

## Source map

| Source | Responsibility |
|---|---|
| `CuboBot_Firmware.ino` | Initializes hardware, coordinates startup, samples battery voltage and runs the main loop |
| `Config.h` | Pin assignments, timing constants and ADXL345 configuration |
| `Display.h/.cpp` | SH1106 OLED initialization, expression rendering and temporary battery/startup overlays |
| `Expressions.h/.cpp` | Expression identifiers and 128×64 monochrome bitmap assets |
| `AnimationController.h/.cpp` | Plays timed sequences of expression frames, including optional loops |
| `BehaviourFSM.h/.cpp` | Manages awake, drowsy, sleeping, waking, knocked-out and recovery states |
| `InputManager.h/.cpp` | Debounces touch, reads ADXL345 acceleration and produces input events |
| `StartupAnimation.h/.cpp` | Runs the boot, glitch and ONLINE reveal sequence |
| `StartupBitmaps.h` | Boot and ONLINE screen bitmap data |
| `BatteryBitmaps.h` | Low, critical/emergency and near-full battery graphics |

## Main loop responsibilities

1. Sample the battery ADC at the configured interval and maintain a rolling average.
2. During startup, allow the startup controller to own the display until its sequence completes.
3. Poll touch, accelerometer and serial-preview events.
4. Update the behaviour state machine.
5. Advance the active animation.
6. Evaluate battery thresholds and update any active battery notification.

## Behaviour state machine

The declared states are:

- `AWAKE`
- `DROWSY`
- `SLEEPING`
- `WAKING`
- `KNOCKED_OUT`
- `RECOVERING`

The state machine handles user interaction and motion events. The sleeping state is an animated idle state; it is distinct from the emergency ESP8266 deep-sleep action in the battery monitor.

## Input processing

The TTP223 signal is debounced before press/release events are generated. A short tap is distinguished from a long press so the firmware can trigger a wink or purring sequence respectively.

The ADXL345 is accessed directly over I²C. At startup, the input manager calibrates the device's natural resting orientation. Filtered acceleration is compared with that reference, and displacement/recovery events require confirmation intervals to avoid reacting to brief noise.

## Battery monitoring

Battery sampling uses a 16-sample rolling average, with samples taken every 25 ms. The voltage estimate is calculated using the current scale constant in the main sketch:

`BATTERY_ADC_SCALE = 6.126f`

This is a one-point calibration against a multimeter. Verify at another battery voltage before treating the conversion as accurate across the operating range. Thresholds, hysteresis, timing and emergency behaviour are documented in the firmware README and `BATTERY_MONITOR_TESTING.md`.

## Design constraints

- OLED bitmap assets are 128×64 monochrome frames (1024 bytes each).
- Animation playback is frame/timer based.
- The OLED and ADXL345 share the I²C bus.
- The TTP223 output is active HIGH.
- Emergency deep sleep does not physically disconnect the LiPo battery.
