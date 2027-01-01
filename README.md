# Heartbeat LED Clock

A digital clock with a heart-shaped LED display, built around the PIC16F887 microcontroller.

![The finished clock running](images/board_running.jpg)

## Features

- Time (HH.MM) on a 4-digit 7-segment display
- Time with seconds, weekday, date and LED mode on a 0.96" OLED
- Heart-shaped ring of red LEDs with four effects: all on, chase, blink and heartbeat
- Time and date set with three buttons and stored in a battery-backed real-time clock

## Hardware

| Part | Purpose |
|---|---|
| PIC16F887 | Main microcontroller, internal 8 MHz oscillator |
| DS3231 module (ZS-042) | Real-time clock, I2C |
| SSD1306 128x64 OLED | Detailed display, I2C |
| 5641AS 4-digit 7-segment (common cathode) | Hours and minutes |
| 2 x 74HC595 | Drive the heart LEDs using 3 PIC pins |
| 4 x 2N2222 | Switch the 7-segment digits |
| DC jack | **5 V only, centre positive. There is no regulator on the board.** |

The board is 100 x 100 mm with 12 heart LEDs. Its KiCad project is in [`HeartbeatClock_100x100`](HeartbeatClock_100x100), and the `fab` folder holds the BOM, schematic PDF and a Gerber zip ready for ordering.

The firmware drives 16 LED outputs and the board uses 12 of them, so the chase effect has a short gap.

### Pin map

| PIC pins | Function |
|---|---|
| RA0-RA3 | 7-segment digits 1-4 |
| RD0-RD7 | Segments A-G and decimal point |
| RC0, RC1, RC2 | 74HC595 data, clock, latch |
| RC3, RC4 | I2C SCL, SDA |
| RB0, RB1, RB2 | MODE, SET, UP buttons |

## Buttons

| Button | Press | Hold for 1 s |
|---|---|---|
| MODE | Next LED effect | - |
| SET | Start editing / next field | 7-segment on/off |
| UP | Increase the selected field | OLED on/off |

SET steps through hour, minute, weekday, date, month and year. Editing ends by itself after 10 s without a button press.

## Programming the PIC

Use the ready-made [`heartbeat_clock_v5.hex`](heartbeat_clock_v5.hex), or open this folder as a project in MPLAB X and build `main code.c` with XC8.

1. Unplug the 5 V supply and connect the programmer to J2. From top to bottom: MCLR, VDD, GND, PGD, PGC, NC.
2. Select PIC16F887, load the hex file, then write and verify.
3. Disconnect the programmer before powering the board from the DC jack.

## Assembled board

![Assembled board](images/board_assembled.jpg)
