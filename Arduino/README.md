# Arduino Firmware

This directory contains the Arduino Uno firmware for the two-space SmartPark prototype. Each scan measures both spaces, updates their red/green indicators, and sends one CSV record per space to the Raspberry Pi over USB serial.

## Hardware

- Arduino Uno
- Two HC-SR04 ultrasonic sensors
- Four LEDs: one red and one green LED per parking space
- Appropriate current-limiting resistors for the LEDs
- USB cable between the Arduino and Raspberry Pi

### Proposed pin map — verify before wiring

No wiring diagram was supplied. The following assignments are defaults in `SmartPark.ino`, not confirmed project wiring:

| Function | Arduino pin |
| --- | --- |
| Space 1 HC-SR04 TRIG / ECHO | D2 / D3 |
| Space 1 red / green LEDs | D6 / D7 |
| Space 2 HC-SR04 TRIG / ECHO | D4 / D5 |
| Space 2 red / green LEDs | D8 / D9 |

Connect sensor VCC to 5 V and GND to Arduino GND. Connect each LED through a current-limiting resistor and share the Arduino ground. Verify the sensor and LED pinout and the proposed assignments before applying power.

## Software and upload

The sketch uses only the Arduino core and does not require third-party libraries.

1. Open `SmartPark.ino` in the Arduino IDE.
2. Select **Arduino Uno** and the correct serial port.
3. Verify the pin map against the actual wiring.
4. Compile and upload the sketch.
5. Open Serial Monitor at **9600 baud** to inspect the stream. Close the monitor before the Raspberry Pi backend opens the same serial port.

## Serial protocol

Each newline-terminated record has three comma-separated fields:

```text
place,distance_cm,etat
```

For example:

```text
1,12.34,OCCUPEE
2,45.67,LIBRE
```

The sketch applies the specified distance formula, `duration × 0.034 / 2`. A distance less than or equal to 20 cm is `OCCUPEE`; a greater distance is `LIBRE`. A missing echo produces `place,INVALID,ERREUR`; both LEDs for that space are turned off so a sensor error is not shown as a free space.

The Raspberry Pi parser must accept this CSV line format at 9600 baud, including the `INVALID,ERREUR` reading. USB serial device names vary by platform and must be selected in the backend configuration.
