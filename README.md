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

The repository holds two KiCad versions of the board:

| Folder | Heart LEDs | Notes |
|---|---|---|
| [`HeartbeatClock_100x100`](HeartbeatClock_100x100) | 12 | 100 x 100 mm, the version shown in the photos |
| [`HeartbeatClock_KiCad`](HeartbeatClock_KiCad) | 16 | Larger board |

Each `fab` folder contains the BOM, schematic PDF, Gerber files and 3D renders.

The firmware is written for 16 LEDs. On the 12-LED board everything works, but the chase effect has a short gap where the four missing LEDs would be.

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

## Testing a new board

[`board_test/board_test.hex`](board_test) checks the board without the OLED or RTC fitted. The heart LEDs should blink every 0.5 s while the 7-segment display alternates between `8.8.8.8.` and `C1d1`. `C0` or `d0` means the SCL or SDA line is stuck low.

![Assembled board](images/board_assembled.jpg)
