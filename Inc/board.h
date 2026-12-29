#ifndef ACCEL_BOARD_H
#define ACCEL_BOARD_H

#include <stdbool.h>
#include <stdint.h>

// Pins, plus PE0 -> EXTI0 for accel data-ready. NVIC is left to the app.
void board_init(void);

// Orange user LED (LD3).
void board_led_set(bool on);

// true = selected (CS low)
void board_accel_cs(bool asserted);

// Busy-wait, only before the scheduler starts. Use vTaskDelay() in tasks.
void board_delay_ms(uint32_t ms);

// From the FreeRTOS tick, so 0 until the scheduler starts.
uint32_t board_millis(void);

// TIM2 free-running at 100 kHz, for FreeRTOS run-time stats. Wraps after
// ~11.9 hours.
void board_runtime_timer_init(void);
uint32_t board_runtime_timer_count(void);

#endif
