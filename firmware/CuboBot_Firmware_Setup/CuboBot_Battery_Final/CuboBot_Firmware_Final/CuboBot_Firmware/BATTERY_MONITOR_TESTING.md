# Cubo battery-voltage monitor — integration and test notes

## Hardware connection

The battery-sense branch must connect to **TP4056 OUT+ before the power switch**. The power branch remains OUT+ → switch → buck-boost VIN. Connect the single 330 kΩ sensing resistor from that OUT+ node to the Wemos D1 mini A0 pin. Keep TP4056 OUT−, converter GND, and Wemos GND common.

The Wemos D1 mini onboard A0 divider is assumed to be 220 kΩ + 100 kΩ. The firmware's nominal conversion factor is therefore:

`Vbattery = analogRead(A0) / 1023 × 6.5`

This factor depends on the exact D1 mini clone and its external A0 full-scale range. It is not a substitute for calibration.

## Serial validation before relying on thresholds

1. Upload the firmware and open Serial Monitor at **115200 baud**.
2. Measure the battery voltage directly at TP4056 OUT+ and OUT− with a multimeter while Cubo is powered on.
3. Compare that reading with the periodic `estimated voltage` serial output.
4. For a calibrated multiplier, calculate:

   `BATTERY_ADC_SCALE = multimeter_voltage × 1023 / averaged_raw_adc`

5. Change only `BATTERY_ADC_SCALE` in `CuboBot_Firmware.ino`, then repeat the comparison at a second battery voltage if possible.

The nominal expected averaged ADC readings are approximately 519 at 3.3 V, 558 at 3.55 V, 582 at 3.7 V, and 661 at 4.2 V. The code inhibits all battery actions if the averaged raw ADC reading is outside 350–750. This is intentional: previous anomalous readings near 8–10 must not be interpreted as a critically empty battery and trigger deep sleep.

**Do not rely on low/critical/emergency thresholds until the serial estimate agrees with the multimeter.** If raw ADC readings remain near 8–10, stop and troubleshoot the A0 wiring/board divider/ADC input; the battery state actions will remain inhibited.

## Firmware behaviour

- Low: at or below 3.70 V, show `BATTERY_2` for 3 seconds once per low-battery episode. Clear the low state at or above 3.80 V.
- Critical: at or below 3.55 V, show `BATTERY_1` for 5 seconds, then repeat every 5 minutes while critical. Recover to Low at or above 3.65 V.
- Emergency: at or below 3.30 V continuously for 30 seconds, show `BATTERY_1` as the final warning for 5 seconds, then call `ESP.deepSleep(0, WAKE_RF_DISABLED)`. A manual power cycle is required to restart.
- Battery Full: at startup only, if the measured voltage remains at or above 4.15 V for 3 seconds, show the supplied `BATTERY_FULL` bitmap for 3 seconds. This is a voltage-based near-full indication, not TP4056 charge-complete or USB-unplug detection.

The ADC uses a 16-sample rolling average, sampled every 25 ms. Existing behaviour, input handling, accelerometer logic, startup animation, and expression assets are otherwise retained.

## Important limitations

- The TP4056 board has no charger-detect signal connected to the Wemos. Firmware cannot determine whether USB is plugged in or whether the TP4056 has terminated charging.
- ESP8266 indefinite deep sleep is not a physical battery disconnect. The Wemos board, regulator, buck-boost converter, and other circuitry may still draw current.
- No compile result is claimed: an Arduino CLI / ESP8266 build toolchain was not available in the execution environment. Compile in the same Arduino IDE setup used for the existing firmware before flashing.
