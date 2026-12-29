## Summary

A small tilt and vibration monitor on FreeRTOS, using only the parts on an STM32F407G-DISC1: the on-board LIS3DSH accelerometer over SPI, the LEDs, the user button, and a UART to a USB FTDI dongle for output and a command line.

## Status
- [x] FreeRTOS bring-up (ARM_CM4F port, static allocation), blinky + UART
- [x] SPI + LIS3DSH driver
- [x] Data-ready EXTI --> task notification --> queue --> UART
- [ ] Processing: tilt angle, tap/shake, RMS vibration
- [ ] LED output
- [ ] UART command line with run-time stats and stack high-water marks
- [ ] UART mutex and priority-inversion demo
- [ ] Watchdog task

Some plotted accelerometer data at 100 Hz from the UART:

![Accelerometer capture](images/day2_accel.svg)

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

- Static checks (cppcheck + clangd):
```
make compdb
tools/check.sh
```
