# Cubo Firmware — Hardware, Behaviour and Battery Monitoring

This directory contains the modular Arduino firmware for Cubo // Experiment 626, based on a Wemos D1 mini (ESP8266).

## Hardware baseline

- Controller: Wemos D1 mini (ESP8266)
- Display: 1.3-inch, 128×64 SH1106 OLED using U8g2
- Touch: TTP223 capacitive sensor, active-HIGH output
- Motion: ADXL345 accelerometer, direct I²C access through Wire.h
- Battery: protected 3.7 V LiPo cell
- Charging/protection: TP4056 HW-373 V1.2.1
- Regulation: fixed 3.3 V buck-boost converter

### Signal wiring

| Signal | Wemos D1 mini | Connected device |
|---|---|---|
| SDA | D2 / GPIO4 | OLED SDA and ADXL345 SDA |
| SCL | D1 / GPIO5 | OLED SCL and ADXL345 SCL |
| Touch input | D5 / GPIO14 | TTP223 OUT |
| 3.3 V | 3V3 | OLED, ADXL345 and TTP223 VCC |
| Ground | GND | Common ground |

OLED address: 0x3C. ADXL345 address: 0x53 (SDO low). Configure the ADXL345 for I²C operation with CS high.

## Power and battery-sense wiring

1. LiPo connects to TP4056 B+ and B−.
2. Protected OUT+ goes through the slide switch to converter VIN+.
3. Protected OUT− connects to converter ground.
4. Converter 3.3 V output powers Wemos 3V3 and peripherals.
5. Battery measurement branches from TP4056 OUT+ through a 330 kΩ resistor to Wemos A0. The sensing branch is upstream of the slide switch.

The Wemos D1 mini has an onboard A0 divider. The external 330 kΩ resistor is used with that onboard network; do not remove or bypass the onboard divider without recalculating the scale.

The TP4056 is not a power-path charger. Switch Cubo off while charging. The battery-full UI is a voltage-based indication, not a charger-termination signal. Confirm converter output is 3.3 V before connecting the controller.

## Normal behaviour

### Startup

1. Boot bitmap.
2. Glitch animation.
3. Typewriter reveal of EXPERIMENT 626:.
4. ONLINE reveal.
5. Short hold, then Happy expression.

### Interaction and idle

- Default awake expression: Happy.
- Random blink interval: approximately 4–7 seconds.
- Short touch: Left Wink.
- Long press (approximately 650 ms): purring sequence.
- 30 seconds of awake inactivity: sleep animation.
- Touch while sleeping: wake sequence.
- Automatic wake after 40 seconds asleep.
- Tilt/displacement: Knocked Out, then recovery when the device returns to its natural orientation.

The sleep animation is a behavioural state, not ESP8266 deep sleep.

## Battery monitoring

The firmware uses averaged ADC readings and threshold hysteresis. Battery alerts take priority over normal expressions and return to the previous normal behaviour after the alert finishes, except for emergency shutdown.

| State | Trigger | Recovery / repeat | Display/action |
|---|---|---|---|
| Low | ≤3.70 V | Recover at ≥3.80 V | Battery 2 for 3 seconds, once per low episode |
| Critical | ≤3.55 V | Recover at ≥3.65 V; repeat every 5 minutes while critical | Battery 1 for 5 seconds |
| Emergency | ≤3.30 V sustained for 30 seconds | Manual power cycle required | Final Battery 1 warning, then indefinite deep sleep |
| Near-full startup indication | ≥4.15 V sustained for a few seconds at startup | Evaluated once per startup | Battery Full bitmap for 3 seconds |

The emergency action is a firmware shutdown using ESP8266 deep sleep with no timed wake. It is not a physical battery disconnect or guaranteed zero-current state. The regulator, charger/protection board and other circuitry may still consume current. Use the physical slide switch to isolate the system when it must be fully off.

The Battery Full graphic is based only on measured battery voltage. It does not read the TP4056 charge-status output and must not be interpreted as proof that charging has completed.

### ADC calibration

Current firmware constant:

    constexpr float BATTERY_ADC_SCALE = 6.126f;

This scale was adjusted using a multimeter comparison at one battery voltage. It is a single-point calibration. Verify the estimate against a multimeter at a second battery voltage, ideally one in the middle of the usable range, before claiming accuracy across the full range.

The monitor uses a 16-sample rolling average. ADC readings and estimated voltage can be inspected through Serial Monitor where enabled by the firmware.

## ADXL345

The accelerometer is accessed directly through I²C; no separate ADXL345 library is required. Keep Cubo still in its intended resting orientation during startup calibration. Recheck the mounting and thresholds if the sensor is moved or rotated in the final enclosure.

Motion detection can override ordinary touch and animation behaviour. If the sensor is not detected or calibration fails, follow the firmware Serial diagnostics; do not assume motion detection is operational.

## Build and upload

1. Open CuboBot_Firmware.ino in Arduino IDE.
2. Install the U8g2 library.
3. Select the Wemos D1 mini / ESP8266 board and the correct port.
4. Verify all wiring, polarity and the regulated 3.3 V rail.
5. Compile and upload.
6. Open Serial Monitor at 115200 baud.
7. Keep Cubo stationary in its natural resting orientation during startup calibration.

## Battery-monitor test guidance

See BATTERY_MONITOR_TESTING.md for a controlled test plan. Do not deliberately discharge a LiPo below its safe operating range to test emergency behaviour. Use a suitable bench supply or controlled test setup where possible, and monitor actual battery voltage with a multimeter.

## Validation notes

- The ADC scale is calibrated at one point only; multi-point verification remains outstanding.
- The near-full state is voltage-based and is not a charger-completion detector.
- Deep sleep does not disconnect the battery electrically.
- This README documents intended/current firmware behaviour; it does not itself establish successful compilation or complete hardware validation.
