# Hardware overview

## Controller and peripherals

| Part | Role | Interface |
|---|---|---|
| Wemos D1 mini (ESP8266) | Main controller | — |
| 1.3-inch SH1106 128×64 OLED | Character display | I²C, address 0x3C |
| ADXL345 | Orientation/displacement sensing | I²C, address 0x53 |
| TTP223 | Capacitive touch input | Digital, active HIGH |
| TP4056 HW-373 V1.2.1 | LiPo charging and protection | Battery/load terminals |
| 7Semi fixed 3.3 V buck-boost converter | Regulated supply | DC power |
| Protected 3.7 V LiPo cell | Battery | DC power |

## Wemos pin map

| Wemos pin | Function |
|---|---|
| D1 / GPIO5 | I²C SCL |
| D2 / GPIO4 | I²C SDA |
| D5 / GPIO14 | TTP223 touch output |
| A0 | Battery-voltage sensing |

The OLED and ADXL345 share the I²C bus. All system grounds are common.

## Power path

- Battery positive/negative connect to TP4056 B+/B−.
- Protected TP4056 OUT+ passes through the slide switch to buck-boost VIN+.
- Protected OUT− connects to converter ground.
- Converter output is set to 3.3 V and feeds the Wemos 3V3 rail and peripherals.
- A separate battery-sense branch connects TP4056 OUT+ through a 330 kΩ resistor to A0, upstream of the slide switch.

The Wemos D1 mini's onboard A0 divider is included in the voltage-scaling calculation. The current firmware scale is a one-point calibrated value; validate against a multimeter at a second voltage.

## Charging and safety notes

- The TP4056 board is not a power-path charger; switch the device off while charging.
- Verify polarity and the converter's 3.3 V output before connecting the Wemos.
- Do not connect the LiPo directly to the Wemos 3V3 pin.
- Firmware deep sleep is not a physical battery disconnect.
- Do not intentionally over-discharge the LiPo to test emergency firmware behaviour.

## Mechanical files

The enclosure is a custom PLA Pro+ 3D print. CAD source, STL/3MF exports, slicer settings and assembly photographs have not yet been added to this repository. They will be documented here when the actual design files are supplied; no placeholder models are included.
