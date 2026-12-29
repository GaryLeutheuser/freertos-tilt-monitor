#include "board.h"
#include "FreeRTOS.h"
#include "hal/gpio.h"
#include "stm32f407xx.h"
#include "task.h"
#include <stdint.h>

// 16 MHz HSI / 16000 = 1 kHz, for the pre-scheduler busy-wait.
#define SYSTICK_RELOAD_1MS UINT32_C(15999)

// DISC1 pin map
#define USART2_TX_PIN 2u   // PA2, AF7 (to FTDI RX)
#define USART2_RX_PIN 3u   // PA3, AF7 (from FTDI TX)
#define LED_ORANGE_PIN 13u // PD13

void board_init(void) {
  // USART2.
  // AF7 on PA2 - TX and PA3 - RX
  gpio_config_af(GPIOA, USART2_TX_PIN, 7, GPIO_PULL_UP, GPIO_PUSH_PULL);
  gpio_config_af(GPIOA, USART2_RX_PIN, 7, GPIO_PULL_UP, GPIO_PUSH_PULL);

  // Orange user LED, starts off.
  gpio_config_output(GPIOD, LED_ORANGE_PIN, GPIO_NO_PULL, GPIO_PUSH_PULL);

  // SysTick: 1 ms period on the processor clock, counter running but
  // interrupt off, so board_delay_ms() can poll it before the scheduler
  // starts. vTaskStartScheduler() reprograms SysTick for the kernel tick
  // (vPortSetupTimerInterrupt in port.c).
  SysTick->LOAD = SYSTICK_RELOAD_1MS;
  SysTick->VAL = 0U;
  SysTick->CTRL = SysTick_CTRL_CLKSOURCE_Msk | SysTick_CTRL_ENABLE_Msk;
}

void board_led_set(bool on) { gpio_write_pin(GPIOD, LED_ORANGE_PIN, on); }

void board_delay_ms(uint32_t ms) {
  // COUNTFLAG sets each time the counter wraps (every 1 ms) and clears on
  // read, so each set read is one elapsed millisecond.
  (void)SysTick->CTRL; // clear a stale COUNTFLAG
  for (uint32_t elapsed = 0U; elapsed < ms;) {
    if ((SysTick->CTRL & SysTick_CTRL_COUNTFLAG_Msk) != 0U) {
      elapsed++;
    }
  }
}

uint32_t board_millis(void) {
  return (uint32_t)(xTaskGetTickCount() * portTICK_PERIOD_MS);
}
