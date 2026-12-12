# ECE 528/L - Robotics and Embedded Systems with Lab

**CSU Northridge**

**Department of Electrical and Computer Engineering**

## Object Detection Lab

## Overview

This lab uses an MSP432P401R LaunchPad to detect objects in front of a two-motor robot and change the drive speed from those measurements. Three Sharp GP2Y0A21YK0F analog distance sensors face left, center, and right. Timer A1 samples all three at 2 kHz through ADC14. Each sample is averaged by a 64-point FIR low-pass filter and converted to millimeters.

SysTick runs the active controller at 100 Hz. The firmware in this repository enables `CONTROLLER_2`, which drives straight and slows down as the nearest object approaches. `CONTROLLER_1` is a proportional wall-following law, and `CONTROLLER_3` backs away from an object closer than 200 mm. Only one of those macros may be defined.

A foreground loop prints raw ADC counts and calibrated distances over UART about ten times per second. `DEBUG_ACTIVE` can be defined to keep that printout while suppressing motor commands.

## Components Used

- TI MSP432P401R LaunchPad, clocked at 48 MHz
- Three Sharp GP2Y0A21YK0F analog distance sensors (about 10 cm to 80 cm)
- Two Pololu gearmotors with the TI-RSLK motor driver, driven by Timer A0 PWM
- USB serial connection to the on-board eUSCI_A0 UART for `printf` telemetry

The gearmotors include encoders. This program does not read them. Speed is an open-loop PWM command.

Sensor and motor connections used by the drivers:

| Function | MSP432 pin |
| --- | --- |
| Right sensor VOUT | P9.0 (A17) |
| Center sensor VOUT | P6.1 (A14) |
| Left sensor VOUT | P9.1 (A16) |
| Sensor VCC / GND | LaunchPad 5 V / GND |
| Motor PWM | P2.6 (TA0.3), P2.7 (TA0.4) |
| Motor direction | P5.4, P5.5 |
| Motor enable | P3.6, P3.7 |

## Analysis and Results

ADC14 converts A17, A14, and A16 as one sequence at 14-bit resolution (counts 0 to 16383), referenced to AVCC and AVSS. The calibration used by `Analog_Distance_Sensor_Calibrate` is

```text
distance_mm = 1195159 / (filtered_count - 1058) + 40
```

If the filtered count is below 2552, the function returns 800 mm so a weak reading is treated as out of range rather than a nearby object.

Timer A1 is clocked from SMCLK divided down to 12 MHz. `CCR0 = 6000` produces a 2 kHz sample interrupt. SysTick reloads every 480000 cycles of the 48 MHz core clock, which is 10 ms, or 100 Hz. Motor PWM from Timer A0 has a 20 ms period (`TIMER_A0_PERIOD_CONSTANT` is 15000, SMCLK divided by 8, up/down counting).

With `CONTROLLER_2` defined, the nearest of the three distances sets both motors to the same command:

| Nearest distance | Motor command |
| --- | --- |
| 250 mm or less | Stop (`Motor_Stop`) |
| Between 250 mm and 400 mm | Linear ramp from PWM compare value 600 up to 2500 |
| 400 mm or more | Cruise at PWM compare value 2500 |

The ramp is

```text
speed = 600 + (2500 - 600) * (nearest_mm - 250) / (400 - 250)
```

So 250 mm commands a stop, 325 mm commands compare value 1550, and 400 mm commands the cruise value 2500.

UART telemetry, printed about every 100 ms while interrupts stay enabled for control, has this form:

```text
ADC raw L(A16)=<count> C(A14)=<count> R(A17)=<count> | Distance mm L=<mm> C=<mm> R=<mm>
```

The foreground loop copies `Raw_ADC_*` and `Converted_Distance_*` with interrupts briefly disabled so one printed line is a single sample, not a mix of two conversions.

`CONTROLLER_1`, if selected instead, holds a 250 mm set point when either side sensor is inside that distance and otherwise uses the average of the left and right readings. Duty commands are `2500 ± 4 * error`, clamped to 1500 through 3500. `CONTROLLER_3` sets a reversing flag below 200 mm and clears it only after the nearest reading reaches 250 mm, so the robot does not chatter at the threshold.

Video of the robot in action:
https://youtube.com/shorts/wQ1hSP6J590?si=3iiGVM5l8XjHas1-

## Known Issues or Limitations

- The Sharp sensor output is nonlinear, and the useful range is about 10 cm to 80 cm. Readings outside that range, or below an ADC count of 2552 after filtering, are forced to 800 mm.
- Ambient infrared, sensor angle, and dark or reflective surfaces change the ADC count for the same physical distance. The three sensors are not individually calibrated.
- Motor speed is open loop. The same PWM compare value does not guarantee the same wheel speed on both sides, and the encoders are not used to correct it.
- `Controller_2` only changes speed. It does not steer around an object that is closer on one side.
- `printf` in the main loop is slow relative to the 2 kHz sampler. Telemetry is limited to about 10 Hz so the UART write stays out of the interrupts.
- Exactly one of `CONTROLLER_1`, `CONTROLLER_2`, and `CONTROLLER_3` must be defined. The project currently defines `CONTROLLER_2`.

## Author Contribution

Brendan:
- Writing the README
- Going over Timer Information
- program verification

Feranmi:
- Writing the program
- Hardware configuration
- Hardware verification

## References

- [Sharp GP2Y0A21YK0F on Pololu](https://www.pololu.com/product/136)
- [Pololu 30:1 gearmotor with encoder](https://www.pololu.com/product/3675)
- MSP432P401R Technical Reference Manual, ADC14, Timer_A, and SysTick chapters
- Jonathan Valvano, *Embedded Systems: Introduction to Robotics*. The FIR filters in `inc/LPF.h` and `src/LPF.c` are from the TI-RSLK MAX library distributed with that text.
- [Markdown basic syntax](https://www.markdownguide.org/basic-syntax/)
