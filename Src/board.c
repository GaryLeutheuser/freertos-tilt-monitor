#include "board.h"
#include "FreeRTOS.h"
#include "hal/gpio.h"
#include "stm32f407xx.h"
#include "task.h"
#include <stdint.h>

// 16 MHz HSI / 16000 = 1 kHz
#define SYSTICK_RELOAD_1MS UINT32_C(15999)

// DISC1 pin map
#define USART2_TX_PIN 2u   // PA2, AF7 (to FTDI RX)
#define USART2_RX_PIN 3u   // PA3, AF7 (from FTDI TX)
#define LED_ORANGE_PIN 13u // PD13
#define SPI1_SCK_PIN 5u    // PA5, AF5 (LIS3DSH SPC)
#define SPI1_MISO_PIN 6u   // PA6, AF5 (LIS3DSH SDO)
#define SPI1_MOSI_PIN 7u   // PA7, AF5 (LIS3DSH SDI)
#define ACCEL_CS_PIN 3u    // PE3, active low (LIS3DSH CS)
#define ACCEL_INT1_PIN 0u  // PE0 (LIS3DSH INT1/DRDY), EXTI line 0

void board_init(void) {
  // USART2.
  // AF7 on PA2 - TX and PA3 - RX
  gpio_config_af(GPIOA, USART2_TX_PIN, 7, GPIO_PULL_UP, GPIO_PUSH_PULL);
  gpio_config_af(GPIOA, USART2_RX_PIN, 7, GPIO_PULL_UP, GPIO_PUSH_PULL);

  // Orange user LED, starts off.
  gpio_config_output(GPIOD, LED_ORANGE_PIN, GPIO_NO_PULL, GPIO_PUSH_PULL);

  // INT1 first so the GPIOE clock is on before we preset CS high.
  gpio_config_input(GPIOE, ACCEL_INT1_PIN, GPIO_NO_PULL);

  // CS high before switching to output so it doesn't glitch low.
  gpio_write_pin(GPIOE, ACCEL_CS_PIN, true);
  gpio_config_output(GPIOE, ACCEL_CS_PIN, GPIO_NO_PULL, GPIO_PUSH_PULL);

  // SPI1, AF5. SCK pull-up for mode 3 idle high. Low speed is only rated
  // to 4 MHz, so bump it.
  gpio_config_af(GPIOA, SPI1_SCK_PIN, 5, GPIO_PULL_UP, GPIO_PUSH_PULL);
  gpio_config_af(GPIOA, SPI1_MISO_PIN, 5, GPIO_NO_PULL, GPIO_PUSH_PULL);
  gpio_config_af(GPIOA, SPI1_MOSI_PIN, 5, GPIO_NO_PULL, GPIO_PUSH_PULL);
  gpio_config_speed(GPIOA, SPI1_SCK_PIN, GPIO_SPEED_MEDIUM);
  gpio_config_speed(GPIOA, SPI1_MOSI_PIN, GPIO_SPEED_MEDIUM);

  // PE0 -> EXTI0, rising edge. NVIC setup is left to the app.
  RCC->APB2ENR |= RCC_APB2ENR_SYSCFGEN;
  __DSB(); // Errata 2.2.13
  SYSCFG->EXTICR[0] =
      (SYSCFG->EXTICR[0] & ~SYSCFG_EXTICR1_EXTI0) | SYSCFG_EXTICR1_EXTI0_PE;
  EXTI->RTSR |= EXTI_RTSR_TR0;
  EXTI->FTSR &= ~EXTI_FTSR_TR0;
  EXTI->PR = EXTI_PR_PR0;
  EXTI->IMR |= EXTI_IMR_MR0;

  // 1 ms SysTick, no interrupt, for board_delay_ms() before the scheduler
  // starts. The port reprograms it in vTaskStartScheduler().
  SysTick->LOAD = SYSTICK_RELOAD_1MS;
  SysTick->VAL = 0U;
  SysTick->CTRL = SysTick_CTRL_CLKSOURCE_Msk | SysTick_CTRL_ENABLE_Msk;
}

void board_led_set(bool on) { gpio_write_pin(GPIOD, LED_ORANGE_PIN, on); }

void board_accel_cs(bool asserted) {
  gpio_write_pin(GPIOE, ACCEL_CS_PIN, !asserted); // active low
}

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

void board_runtime_timer_init(void) {
  RCC->APB1ENR |= RCC_APB1ENR_TIM2EN;
  __DSB(); // Errata 2.2.13

  // 16 MHz / 160 = 100 kHz. ARR is already 0xFFFFFFFF out of reset.
  TIM2->PSC = 159U;
  // PSC is buffered, so force an update to load it now.
  TIM2->EGR = TIM_EGR_UG;
  TIM2->SR = 0U;
  TIM2->CNT = 0U;
  TIM2->CR1 = TIM_CR1_CEN;
}

uint32_t board_runtime_timer_count(void) { return TIM2->CNT; }
