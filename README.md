 
# CUBO // EXPERIMENT 626

### An interactive OLED desk companion built around embedded electronics, motion sensing, and character-driven firmware.

Cubo is a compact, Stitch-inspired desktop companion designed to combine embedded systems engineering with expressive, interactive behaviour. Built around an ESP8266-based controller, Cubo uses an OLED display, capacitive touch sensing, and an accelerometer to respond to user interactions through a collection of animated expressions and behavioural states.

The project explores the intersection of **embedded firmware, human-machine interaction, low-power electronics, and 3D-printed enclosure design**.

---

## Overview

Cubo is designed to feel less like a conventional electronic gadget and more like a small desktop character. Its expressions and animations are controlled by a state-based firmware architecture, while its sensors allow it to respond to touch, movement, and inactivity.

**Key features**

- Animated facial expressions on a 128 × 64 OLED display.
- Capacitive touch interaction for expressions and behavioural sequences.
- Accelerometer-based movement detection and knockout/recovery animations.
- Automatic blinking, sleep, and wake behaviour.
- LiPo battery-powered operation with onboard charging and voltage regulation.
- Battery monitoring with low-battery, critical-battery, and near-full notifications.
- Compact, custom-designed 3D-printed enclosure.

---

## Hardware Architecture

Cubo uses an ESP8266-based Wemos D1 Mini as its main controller. The system integrates display output, touch input, motion sensing, and battery-powered operation.

| Component | Function |
|---|---|
| Wemos D1 Mini (ESP8266) | Main microcontroller |
| 1.3-inch SH1106 OLED | 128 × 64 animated display |
| TTP223 touch sensor | Capacitive touch input |
| ADXL345 accelerometer | Motion and orientation detection |
| 3.7 V LiPo battery | Portable power source |
| TP4056 charging module | LiPo charging and protection |
| 7Semi 3.3 V buck-boost converter | Regulated supply for the electronics |
| Custom 3D-printed enclosure | Mechanical housing |

### Pin Configuration

| Interface | Wemos D1 Mini |
|---|---|
| OLED SDA | D2 / GPIO4 |
| OLED SCL | D1 / GPIO5 |
| ADXL345 SDA | D2 / GPIO4 |
| ADXL345 SCL | D1 / GPIO5 |
| TTP223 output | Configured digital input |
| Battery voltage sensing | A0 |

The OLED and ADXL345 share the I²C bus. The ADXL345 operates at I²C address `0x53`, while the OLED uses address `0x3C`.

### Power Architecture

The system is powered by a rechargeable 3.7 V LiPo battery.

The power path is organised as follows:

1. The LiPo battery connects to the TP4056 charging and protection module.
2. The protected output passes through the main slide switch.
3. The switched supply feeds the 3.3 V buck-boost converter.
4. The regulated output powers the Wemos D1 Mini and connected peripherals.
5. A separate voltage-sensing branch feeds the Wemos A0 input for battery monitoring.

The battery monitoring circuit uses a 330 kΩ external resistor in conjunction with the Wemos onboard voltage-divider network. The firmware uses a calibrated ADC scaling factor of 6.126; this is a one-point calibration and should be treated as an approximate measurement until validated at additional battery voltages.

---

## Firmware Architecture

The firmware is organised into modular components to separate display rendering, input acquisition, behavioural logic, and animation management.

| Module | Responsibility |
|---|---|
| `CuboBot_Firmware.ino` | Main application setup and execution |
| `Config.h` | Pin assignments, configuration values, and system constants |
| `Display.cpp / .h` | OLED initialisation and display operations |
| `Expressions.cpp / .h` | Bitmap definitions for facial expressions |
| `AnimationController.cpp / .h` | Animation sequencing and expression transitions |
| `BehaviourFSM.cpp / .h` | Behavioural state management |
| `InputManager.cpp / .h` | Touch and sensor input processing |
| `StartupAnimation.cpp / .h` | Startup sequence and introductory animation |
| `BatteryBitmaps.h` | Battery notification graphics |
| `StartupBitmaps.h` | Startup graphics |

### Behavioural Model

Cubo's behaviour is managed through a finite-state-machine approach. Sensor inputs and elapsed-time conditions determine transitions between behavioural states, while the animation controller handles the corresponding visual sequences.

The firmware includes:

- **Startup:** Boot graphic, glitch animation, and an introductory text sequence.
- **Idle:** Default happy expression with periodic blinking.
- **Touch interaction:** Short touch triggers a wink; a longer press initiates a purring sequence.
- **Sleep:** Inactivity triggers a sleep animation, with touch-based wake-up and automatic recovery.
- **Motion response:** Detected movement can trigger a knockout animation followed by recovery.
- **Battery monitoring:** Voltage-based notifications are integrated into the normal behaviour flow.

Battery notifications are designed to return to the previous behavioural expression after the notification sequence finishes, rather than permanently interrupting normal operation.

---

## Display and Interaction Guide

Cubo uses bitmap-based facial expressions and animations to communicate its behavioural state.

| Behaviour | Description |
|---|---|
| Happy | Default idle expression |
| Blink | Brief automatic eye animation |
| Wink | Triggered by a short touch |
| Purr | Triggered by a sustained touch |
| Sleep | Entered after inactivity |
| Wake | Returns from sleep following interaction |
| KO | Triggered by detected movement |
| Recovery | Animation following the knockout sequence |
| Battery Full | Near-full voltage notification at startup |
| Battery Low | Low-battery warning |
| Battery Critical | Critical-battery warning |

The display graphics are stored as bitmap assets and rendered through the display and animation modules.

---

## Battery Management

Battery monitoring is implemented using the ESP8266 ADC and a rolling average of sampled readings.

| Condition | Voltage threshold | Firmware response |
|---|---:|---|
| Near full | ≥ 4.15 V | Battery Full notification at startup |
| Low | ≤ 3.70 V | Battery Low notification |
| Critical | ≤ 3.55 V | Repeating critical warning |
| Emergency | ≤ 3.30 V | Final warning followed by deep sleep |

Recovery thresholds and notification intervals are configured in the firmware to reduce repeated warnings around threshold boundaries.

The emergency deep-sleep condition is a firmware-level failsafe, not a substitute for hardware battery protection. The TP4056 protection circuit remains responsible for the battery's hardware-level protection.

---

## Repository Structure

```text
Cubo_Bot/
│
├── docs/
│   ├── hardware-overview.md
│   ├── firmware-architecture.md
│   └── display-frames.md
│
├── firmware/
│   └── CuboBot_Firmware/
│       ├── CuboBot_Firmware.ino
│       ├── Config.h
│       ├── AnimationController.cpp
│       ├── AnimationController.h
│       ├── BehaviourFSM.cpp
│       ├── BehaviourFSM.h
│       ├── Display.cpp
│       ├── Display.h
│       ├── Expressions.cpp
│       ├── Expressions.h
│       ├── InputManager.cpp
│       ├── InputManager.h
│       ├── BatteryBitmaps.h
│       ├── StartupAnimation.cpp
│       ├── StartupAnimation.h
│       └── ...
│
├── mechanical/
│   └── Enclosure and 3D-print design files
│
├── README.md
├── LICENSE
└── .gitignore
```

The directory listing above describes the intended organisation. Retain only paths and filenames that are actually present in the repository.

---

## Getting Started

### Requirements

- Arduino IDE or a compatible Arduino development environment.
- ESP8266 board support package.
- Wemos D1 Mini.
- U8g2 graphics library.
- ADXL345 and TTP223 hardware modules.
- The firmware source files provided in this repository.

### Setup

1. Clone or download this repository.
2. Install the ESP8266 board support package in the Arduino IDE.
3. Install the U8g2 library.
4. Open `CuboBot_Firmware.ino` from the firmware directory.
5. Select the appropriate ESP8266 board and port.
6. Verify the hardware connections against the hardware documentation.
7. Compile and upload the firmware to the Wemos D1 Mini.

Refer to the documentation in `docs/` for additional hardware, firmware, and display information.

---

## Design Philosophy

Cubo was developed as an exploration of how a relatively small embedded system can exhibit personality through carefully designed interactions.

Rather than relying on a large display or complex computing platform, the project uses a constrained set of hardware resources, bitmap animation, sensor inputs, and structured firmware to create an expressive user experience.

The project brings together:

- Embedded C++ development.
- Microcontroller interfacing and I²C communication.
- Finite-state-machine-based behaviour design.
- OLED graphics and bitmap animation.
- LiPo battery management and power regulation.
- PCB-level wiring and electronic integration.
- CAD and 3D-printed mechanical design.

---

## Acknowledgements

Cubo is an independently developed personal electronics project, built through iterative hardware prototyping, firmware development, and enclosure design.

**CUBO // EXPERIMENT 626**

*A little experiment in electronics, personality and curiosity.*
