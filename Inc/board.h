#ifndef ACCEL_BOARD_H
#define ACCEL_BOARD_H

#include <stdbool.h>
#include <stdint.h>

void board_init(void);

// Orange user LED (LD3).
void board_led_set(bool on);

// Busy-wait using SysTick. Only for use before vTaskStartScheduler(): after
// that the port reprograms SysTick for the kernel tick, so a wrap is no
// longer 1 ms, and a task should block with vTaskDelay() instead of spinning.
void board_delay_ms(uint32_t ms);

// Milliseconds since the scheduler started, from the FreeRTOS tick count.
// Stays at 0 before vTaskStartScheduler().
uint32_t board_millis(void);

#endif
