# Cubo — Experiment 626

> A little experiment in electronics, personality and curiosity.

Cubo is a rechargeable, animated OLED desk companion built around a Wemos D1 mini (ESP8266). It combines bitmap expressions, capacitive-touch interaction, motion-aware reactions and battery monitoring in a compact 3D-printed enclosure.

**Project status:** Integrated prototype; final firmware integration and hardware validation are in progress.

## Hardware

| Component | Purpose |
|---|---|
| Wemos D1 mini (ESP8266) | Main controller |
| 1.3-inch 128×64 SH1106 OLED | Expression display |
| TTP223 capacitive touch module | User interaction |
| ADXL345 accelerometer | Motion/orientation detection |
| Protected 3.7 V, 1000 mAh LiPo | Portable power |
| TP4056 HW-373 V1.2.1 | Charging and battery protection |
| 7Semi fixed 3.3 V buck-boost converter | Regulated system supply |
| Slide switch | Main power control |
| PLA Pro+ printed enclosure | Mechanical housing |

### Signal connections

| Signal | Wemos D1 mini | Connected device |
|---|---|---|
| I²C SDA | D2 / GPIO4 | OLED SDA and ADXL345 SDA |
| I²C SCL | D1 / GPIO5 | OLED SCL and ADXL345 SCL |
| Touch signal | D5 / GPIO14 | TTP223 OUT |
| 3.3 V | 3V3 | OLED, ADXL345, TTP223 |
| Ground | GND | Common ground |

I²C addresses: OLED 0x3C; ADXL345 0x53 (SDO low).

### Power architecture

- LiPo connects to TP4056 B+ and B−.
- Protected OUT+ passes through the slide switch to buck-boost VIN+.
- OUT− connects to converter ground.
- The regulated 3.3 V output powers the Wemos 3V3 pin and peripherals; all grounds are common.
- Battery sensing branches from TP4056 OUT+ through a 330 kΩ resistor to Wemos A0. This branch is upstream of the slide switch.

**Charging note:** The TP4056 is not a power-path charger. Switch Cubo off while charging. Do not connect the LiPo directly to the Wemos 3V3 rail. Verify polarity and converter output before connecting the controller.

## Behaviour

| Trigger | Behaviour |
|---|---|
| Power-on | Boot bitmap, glitch sequence, startup text, then Happy |
| Awake idle | Happy with random blinks every 4–7 seconds |
| Short touch | Left wink |
| Long touch (about 650 ms) | Purring sequence |
| Awake inactivity (30 s) | Sleep transition |
| Touch while sleeping | Wake sequence |
| Sleep timeout (40 s) | Automatic wake |
| Sustained orientation displacement | Knocked Out |
| Return to natural orientation | Recovery sequence, then Happy |

## Battery monitoring

Battery voltage is estimated from averaged ADC readings. The configured scale is 6.126 and was calibrated against a multimeter at one voltage point; a second-point check is still needed before claiming full-range accuracy.

| State | Entry condition | Recovery | Indication |
|---|---:|---:|---|
| Low | ≤3.70 V | ≥3.80 V | Battery 2 for 3 s, once per episode |
| Critical | ≤3.55 V | ≥3.65 V | Battery 1 for 5 s, repeated every 5 min |
| Emergency | ≤3.30 V for 30 s | Manual power cycle | Final Battery 1 warning, then indefinite deep sleep |
| Near-full startup | ≥4.15 V at startup | Startup-only check | Battery Full for 3 s |

Emergency deep sleep is a firmware-level shutdown, not a physical battery disconnect. The regulator and other circuitry may still draw current. The Battery Full indication is voltage-based and does not confirm charger termination.

## Firmware

The Arduino sketch is in firmware/CuboBot_Firmware/. The code is divided into display, expression assets, animation, behaviour-state management, input handling and startup modules.

| File | Responsibility |
|---|---|
| CuboBot_Firmware.ino | Application entry point |
| Config.h | Pins, timing, thresholds and calibration |
| Display.* | OLED initialization and rendering |
| Expressions.* | Expression identifiers and bitmap assets |
| AnimationController.* | Timed animation playback |
| BehaviourFSM.* | Behaviour state machine |
| InputManager.* | Touch and accelerometer processing |
| StartupAnimation.* | Startup sequence |
| BatteryBitmaps.h | Battery warning/full bitmaps |

### Build and upload

1. Open firmware/CuboBot_Firmware/CuboBot_Firmware.ino in Arduino IDE.
2. Install the U8g2 library.
3. Select the Wemos D1 mini / ESP8266 board and serial port.
4. Verify wiring and the regulated 3.3 V rail.
5. Compile and upload.
6. Open Serial Monitor at 115200 baud.
7. Keep Cubo stationary in its natural resting orientation during startup calibration.

See the [firmware guide](firmware/CuboBot_Firmware/README.md), [battery-monitor test notes](firmware/CuboBot_Firmware/BATTERY_MONITOR_TESTING.md), [hardware overview](docs/hardware-overview.md), [firmware architecture](docs/firmware-architecture.md), and [display-frame guide](docs/display-frames.md) for engineering details.

## Validation notes

- The ADC scale is calibrated at one point; multi-point verification remains outstanding.
- Battery Full is a voltage-based indicator, not a charger-completion detector.
- Emergency deep sleep does not electrically isolate the battery.
- Runtime observations are approximate and should not be treated as guaranteed specifications.
- This documentation does not claim a successful firmware build unless supported by a build log or CI result.

## Repository structure

- `firmware/CuboBot_Firmware/` — Arduino application source and firmware notes
- `docs/` — hardware, firmware architecture and display-frame documentation
- `LICENSE` — project license

Only directories containing committed files are represented in Git. Final enclosure CAD / printable files and project photographs will be added when supplied; no empty placeholder directories are maintained.

## License

MIT License. See LICENSE.


## Mechanical design and 3D printing

The enclosure is a PLA Pro+ 3D-printed assembly. Final STL/3MF print files and editable CAD source will be added after the final files are supplied and reviewed. Until then, this repository does not include placeholder or unverified mechanical files.
