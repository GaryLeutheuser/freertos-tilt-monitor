## Summary

A small tilt and vibration monitor on FreeRTOS, using only the parts on an STM32F407G-DISC1: the on-board LIS3DSH accelerometer over SPI, the LEDs, the user button, and a UART to a USB FTDI dongle for output and a command line.

## Status
- [x] FreeRTOS bring-up (ARM_CM4F port, static allocation), blinky + UART
- [x] SPI + LIS3DSH driver
- [x] Data-ready EXTI --> task notification --> queue --> UART
- [x] Processing: single-axis tilt
- [x] 2-axis tilt (roll + pitch) and LED bubble level (PWM for brightness)
- [ ] UART command line with run-time stats and stack high-water marks
- [ ] UART mutex and priority-inversion demo
- [ ] Watchdog task

Later:
- [ ] RMS vibration (needs higher ODR, see lis3dsh TODO)

Some plotted accelerometer data at 100 Hz from the UART:

![Accelerometer capture](images/day2_accel.svg)

Single-axis tilt (roll about X), from a separate capture: 10-sample average printed at 10 Hz, as the board is rolled to about -90 and +90 deg and set back down flat:

![Tilt capture](images/day3_tilt.svg)

Two-axis tilt, roll and pitch, from another capture: 10-sample average at 10 Hz, as the board is leaned around in a figure-eight within about +-45 deg:

![Roll and pitch capture](images/day4_roll_pitch.svg)

The LEDs as a bubble level: each LED brightens with tilt in its direction, full at 15 deg, and all four on means the tilt data is stale.

[Demo video (MP4, 11 s)](https://github.com/user-attachments/assets/d65f5bc2-5d77-4d0c-ae7c-bcd716e0a0fd)

Current statistics:
```
== task stats ==
stats: 0.4% cpu | stack free: 41 words
IDLE: 92.8% cpu | stack free: 104 words
sampling: 3.0% cpu | stack free: 66 words
processing: 1.4% cpu | stack free: 48 words
ledOutput: 0.1% cpu | stack free: 40 words
serialOutput: 2.0% cpu | stack free: 42 words
```

## Hardware

Just the DISC1 (MB997 rev E, so a LIS3DSH) and an FTDI dongle on USART2: PA2 TX, PA3 RX, 115200 8N1.

## Building

To clone, use `git clone --recurse-submodules`. The FreeRTOS kernel is a submodule in `third_party/freertos`.

This project relies on Arm GCC (`arm-none-eabi-gcc` with `arm-none-eabi-newlib`) and pyOCD. See the `makefile`.

- Building:
```
make BUILD=debug
make BUILD=prod
```

- Flashing:
```
make BUILD=debug flash
make BUILD=prod flash
```

- Unit tests (host gcc + Unity, pure-C modules only):
```
make test
```

- Static checks (cppcheck + clangd):
```
make compdb
tools/check.sh
```
