# Arduino-Based Smoke Detection and Fire Alert System

An Arduino-based smoke-monitoring prototype that reads an **MQ-2 gas/smoke sensor**, evaluates its analog output against configurable thresholds, and provides local warning indications through an active buzzer and red LED. A green LED indicates the normal operating state.

This repository contains the Arduino firmware and the hardware/setup documentation for the prototype.

> **Important project note:** The sketch in this repository is a reconstructed, working baseline for the hardware configuration documented below. It is not verified as the original historical DSM project sketch. Confirm the actual components and wiring against your physical prototype before using or presenting it as a record of the original build.

---

## Prototype

<p align="center">
  <img src="./prototype.jpg" alt="Arduino UNO connected to an MQ-2 sensor module, two LEDs on a breadboard, and a buzzer" width="600">
</p>

> **Wiring note:** In this photo, the MQ-2 signal wire is connected to a digital pin. The firmware and pin table below expect **MQ-2 AO → A0**, so move that wire before uploading this sketch.

## Architecture

### System block diagram

```mermaid
flowchart LR
    PWR["USB 5 V supply"] --> UNO
    MQ2["MQ-2 sensor module"] -- "AO to A0" --> ADC

    subgraph UNO["Arduino UNO"]
        direction TB
        ADC["10-bit ADC"] --> AVG["Average of 10 samples"]
        AVG --> HYS["Threshold check with hysteresis"]
        HYS --> STATE["Alarm state"]
    end

    STATE -- "D8" --> BUZ["Active buzzer"]
    STATE -- "D9" --> RED["Red LED"]
    STATE -- "D10" --> GRN["Green LED"]
    STATE -- "9600 baud" --> SER["Serial Monitor"]
```

### Firmware state diagram

```mermaid
stateDiagram-v2
    state "Warm-up (green LED on)" as Warmup
    state "Normal (green LED on)" as Normal
    state "Alarm (buzzer on, red LED blinking)" as Alarm

    [*] --> Warmup: power on / reset
    Warmup --> Normal: 60 s elapsed
    Normal --> Alarm: reading ≥ 350
    Alarm --> Normal: reading ≤ 310
```

---

## Project overview

The system continuously samples the MQ-2 module's analog output after a startup stabilization delay. It uses two threshold values (hysteresis) so that the alarm does not rapidly switch on and off when the reading fluctuates near the trigger point.

### Operating behaviour

| Condition | Green LED | Red LED | Active buzzer | Serial Monitor |
|---|---|---|---|---|
| Startup stabilization | ON | OFF | OFF | Countdown / stabilization message |
| Normal reading | ON | OFF | OFF | `NORMAL` and analog reading |
| Reading reaches trigger threshold | OFF | Blinks | ON | `SMOKE ALERT` and warning message |
| Reading falls to clear threshold | ON | OFF | OFF | Returns to `NORMAL` |

The firmware reports the sensor's **raw analog reading**. It does not calculate a calibrated smoke concentration, ppm value, or fire probability.

## Hardware requirements

The firmware is written for the following assumed configuration:

| Component | Quantity | Purpose |
|---|---:|---|
| Arduino UNO (5 V logic) | 1 | Main microcontroller |
| MQ-2 smoke / combustible-gas sensor module with analog output | 1 | Provides an analog gas/smoke response |
| Active buzzer module | 1 | Audible warning |
| Red LED | 1 | Alarm indication |
| Green LED | 1 | Normal-status indication |
| 220 Ω resistors | 2 | LED current limiting |
| Breadboard and jumper wires | As required | Prototyping connections |
| USB cable / suitable 5 V supply | 1 | Power and programming |

**Sensor note:** The MQ-2 is a broad-response gas sensor. Its output is affected by multiple gases, environmental conditions, sensor age, and warm-up/conditioning. A threshold crossing should be interpreted as a sensor warning, not proof of a fire or identification of a particular gas.

## Pin connections

Connect the components as shown below. All modules must share a common GND.

| Component pin | Arduino UNO pin |
|---|---|
| MQ-2 AO (analog output) | A0 |
| MQ-2 VCC | 5V |
| MQ-2 GND | GND |
| Active buzzer (+ / signal) | D8 |
| Active buzzer (- / GND) | GND |
| Red LED anode | D9 through a 220 Ω resistor |
| Red LED cathode | GND |
| Green LED anode | D10 through a 220 Ω resistor |
| Green LED cathode | GND |

Check the labels and polarity on your specific MQ-2 and buzzer modules before powering the circuit. Ensure the sensor module's analog output does not exceed the Arduino UNO's analog-input voltage limit.

## Firmware

Main sketch: **[`Smoke_Detection_Fire_Alert.ino`](./Smoke_Detection_Fire_Alert.ino)**

The firmware uses the Arduino core only; no third-party Arduino libraries are required.

### Main configuration

The following constants are defined near the beginning of the sketch:

| Constant | Default | Description |
|---|---:|---|
| `MQ2_PIN` | `A0` | MQ-2 analog input |
| `BUZZER_PIN` | `8` | Active buzzer output |
| `RED_LED_PIN` | `9` | Red alarm LED |
| `GREEN_LED_PIN` | `10` | Green normal-status LED |
| `SMOKE_TRIGGER_LEVEL` | `350` | Turns the alarm on at or above this raw ADC reading |
| `SMOKE_CLEAR_LEVEL` | `310` | Clears the alarm at or below this raw ADC reading |
| `SENSOR_STARTUP_MS` | `60000` ms | Firmware startup stabilization delay |
| `BLINK_INTERVAL_MS` | `250` ms | Red LED toggle interval |
| `SERIAL_INTERVAL_MS` | `1000` ms | Serial status reporting interval |

The trigger and clear values are **example starting values**, not universal MQ-2 calibration values. Adjust them only after observing your own sensor's readings and validating the circuit.

### Detection logic

1. Initialize the digital output pins and Serial communication at 9600 baud.
2. Keep the normal indicator active during the firmware's 60-second startup delay.
3. Read the MQ-2 analog input ten times and average the samples.
4. Activate the alarm when the reading is greater than or equal to `SMOKE_TRIGGER_LEVEL`.
5. While the alarm is active, keep the active buzzer ON and blink the red LED.
6. Clear the alarm only when the reading is less than or equal to `SMOKE_CLEAR_LEVEL`.
7. Print the raw analog reading and current status to the Serial Monitor.

The separate trigger and clear thresholds implement **hysteresis**. This reduces repeated switching when the sensor reading fluctuates around the alarm threshold.

## Getting started

### 1. Install the Arduino IDE

Install the Arduino IDE from the official [Arduino Software](https://www.arduino.cc/en/software) page.

### 2. Open the sketch

Open `Smoke_Detection_Fire_Alert.ino` in the Arduino IDE.

### 3. Connect the board

Connect the Arduino UNO through USB. Wire the MQ-2 module, buzzer, and LEDs according to the pin-connection table.

### 4. Select the board and port

In the Arduino IDE, select:

- **Board:** Arduino UNO
- **Port:** The serial port assigned to your Arduino

### 5. Compile and upload

Click **Verify** to compile, then **Upload** to transfer the firmware to the board.

### 6. Monitor sensor output

Open **Tools → Serial Monitor** and set the baud rate to **9600**. Observe the raw MQ-2 readings and status messages.

## Calibration and testing

The thresholds must be calibrated for the particular sensor module and test environment.

1. Confirm the wiring and power connections before applying power.
2. Allow the MQ-2 sensor to warm up and condition according to the sensor/module manufacturer's instructions. The sketch's 60-second delay is only a firmware startup delay; it does **not** guarantee that the sensor has completed its required preheating or conditioning.
3. Observe and record the raw readings in a clean-air baseline environment.
4. Use an appropriate, controlled, safe test method to observe how readings change. Do not use an open flame or deliberately create a hazardous atmosphere.
5. Set `SMOKE_TRIGGER_LEVEL` above the normal baseline but below the validated test response.
6. Set `SMOKE_CLEAR_LEVEL` below the trigger value to provide hysteresis.
7. Repeat the test and confirm that the buzzer and LEDs behave as expected.

The Arduino UNO's `analogRead()` normally returns a raw 10-bit reading from 0 to 1023. These readings are not ppm measurements. Do not compare thresholds across different sensor modules as if they were calibrated measurements.

## Repository structure

```text
Arduino-Based-Smoke-Detection-and-Fire-Alert-System/
├── Smoke_Detection_Fire_Alert.ino   # Arduino firmware
├── README.md                        # Project documentation
├── prototype.jpg                    # Photo of the hardware prototype
└── LICENSE                          # MIT License
```

## Troubleshooting

| Issue | Checks |
|---|---|
| Serial Monitor shows no output | Check the selected port and set baud rate to 9600. |
| Sensor reading is always 0 or 1023 | Check MQ-2 power, GND, AO wiring, and module output. |
| Alarm triggers immediately | Allow appropriate sensor warm-up; inspect baseline readings and recalibrate the example thresholds. |
| Buzzer does not sound | Confirm that the buzzer is an active type, verify polarity, and check the D8 connection and its current requirements. |
| LED does not illuminate | Check LED polarity, resistor wiring, common GND, and the configured D9/D10 pins. |
| Alarm repeatedly switches | Re-check the trigger and clear thresholds; maintain a suitable gap between them. |

## Limitations and safety

- This is an educational embedded-systems prototype, not a certified smoke detector or life-safety system.
- The MQ-2 responds to multiple gases and environmental factors; it cannot independently confirm that a fire is present.
- The sketch uses example raw ADC thresholds and does not implement certified calibration, fault supervision, battery backup, connectivity, or remote notifications.
- A sensor, wiring, power, or software failure may prevent an alert from being generated.
- Do not use this project as a replacement for approved smoke alarms, fire detection equipment, or building safety systems. Follow local fire-safety requirements and the sensor manufacturer's documentation.

## License

This project is distributed under the [MIT License](./LICENSE). See the `LICENSE` file for details.

---

**Repository:** [darshanbhadane2007-star/Arduino-Based-Smoke-Detection-and-Fire-Alert-System](https://github.com/darshanbhadane2007-star/Arduino-Based-Smoke-Detection-and-Fire-Alert-System)
