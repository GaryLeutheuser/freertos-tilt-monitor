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

// The 4 user LEDs, in TIM4 channel order (CH1-CH4 on PD12-PD15, AF2).
typedef enum {
  BOARD_LED_GREEN = 0,  // LD4, PD12
  BOARD_LED_ORANGE = 1, // LD3, PD13
  BOARD_LED_RED = 2,    // LD5, PD14
  BOARD_LED_BLUE = 3,   // LD6, PD15
} board_led_t;

#define BOARD_LED_DUTY_MAX 1000U

// PD12-PD15 to TIM4 PWM at 1 kHz, all off. Breaks board_led_set() (PD13).
void board_leds_pwm_init(void);

// 0..BOARD_LED_DUTY_MAX, clamped. Glitch-free (CCR preload), any task.
void board_led_duty(board_led_t led, uint16_t duty);

// TIM2 free-running at 100 kHz, for FreeRTOS run-time stats. Wraps after
// ~11.9 hours.
void board_runtime_timer_init(void);
uint32_t board_runtime_timer_count(void);

#endif
