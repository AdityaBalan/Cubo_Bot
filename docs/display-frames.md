# Display frames and animation assets

Cubo's face is rendered as monochrome 128×64 bitmap frames for the SH1106 OLED. The bitmap data is stored in program memory (`PROGMEM`) to avoid consuming the ESP8266's limited RAM with large image arrays.

## Expression frame inventory

The following expression identifiers are declared in `Expressions.h` and backed by bitmap assets in `Expressions.cpp`.

| Frame identifier | Use |
|---|---|
| `HAPPY` | Default awake expression |
| `BLINK_PARTIAL` | Intermediate blink frame |
| `BLINK` | Fully closed blink |
| `WINK_LEFT` | Short-touch response |
| `WINK_RIGHT` | Available alternate wink expression |
| `SLEEP_1`, `SLEEP_2`, `SLEEP_3` | Sleep transition/sequence |
| `WAKE_1`, `WAKE_2`, `WAKE_3` | Wake sequence |
| `KNOCKED_OUT` | Displacement/knockout expression |
| `RECOVERY_1`, `RECOVERY_2` | Recovery sequence |
| `PURR_1`, `PURR_2`, `PURR_3` | Long-press purring sequence |

## Startup frames

`StartupBitmaps.h` contains:

- `BOOT_SCREEN_BITMAP` — initial boot screen.
- `ONLINE_SCREEN_BITMAP` — screen used for the glitch transition and progressive text reveal.

The startup controller sequences the boot image, glitch effect and ONLINE reveal before handing display control to the normal behaviour state machine.

## Battery frames

`BatteryBitmaps.h` contains:

- `BATTERY_1` — critical and emergency warning.
- `BATTERY_2` — low-battery warning.
- `BATTERY_FULL` — voltage-based near-full indication shown during startup.

The near-full graphic does not detect TP4056 charge termination.

## Animation implementation

`AnimationController` accepts an array of `AnimationFrame` entries. Each entry pairs an expression identifier with a duration in milliseconds. Sequences can be played once or looped from a specified frame index.

The frame durations and state transitions are defined in the firmware implementation. Refer to `Config.h` and `BehaviourFSM.cpp` rather than duplicating timing constants in this document.

## Adding or replacing a frame

1. Prepare a 128×64 monochrome image.
2. Convert it to a byte array compatible with the U8g2 bitmap renderer.
3. Add the array to the appropriate bitmap source file using `PROGMEM`.
4. Add or update the expression identifier in `Expressions.h`.
5. Register the asset in `Expressions.cpp` and verify its dimensions.
6. Reference the expression in the relevant animation/state sequence.
7. Compile and test on the SH1106 display; verify orientation, bit order and visual bounds.

Do not add a rendered preview image to this repository unless it corresponds to the actual bitmap used by the firmware. A visual frame gallery can be added later alongside verified captures from the running device.
