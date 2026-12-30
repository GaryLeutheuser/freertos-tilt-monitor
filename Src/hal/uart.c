#include "hal/uart.h"
#include "stm32f4xx.h"
#include "util/fmt.h"
#include <stdbool.h>
#include <stddef.h>

void uart_init(void) {
  // Enable USART2 clock
  RCC->APB1ENR |= RCC_APB1ENR_USART2EN;
  // Errata 2.2.13
  __DSB();

  // For a baud of 115200: divider is
  // 16,000,000 / (16 * 115,200) = 8.68
  // Mantissa, BRR[15:4]: 8
  // Fraction, BRR[3:0]: 11
  // Keep this fixed value for now.
  USART2->BRR = (8 << 4) | 11;

  // Transmit enable.
  USART2->CR1 |= USART_CR1_TE;

  // Enable USART2.
  USART2->CR1 |= USART_CR1_UE;
}

// Note that this busy-waits on TXE (about 87 us per byte at 115200), and
// two tasks calling it can interleave their output: there is no locking yet.
void uart_puts(const char *s) {
  while (*s != '\0') {
    // Wait for transmit data register empty
    while (!(USART2->SR & USART_SR_TXE)) {
    }

    // Send byte
    USART2->DR = (uint8_t)*s;
    ++s;
  }
}

// So we have some number support without needing to
// implement an entire formatter yet (or maybe ever; we'll see).
void uart_put_hex32(uint32_t value) {
  static const char digits[] = "0123456789abcdef";
  char buf[11]; // "0x" + 8 digits + '\0'

  buf[0] = '0';
  buf[1] = 'x';
  for (uint32_t i = 0U; i < 8U; i++) {
    uint32_t shift = 28U - (4U * i); // top nibble first
    buf[2U + i] = digits[(value >> shift) & 0xFU];
  }
  buf[10] = '\0';

  uart_puts(buf);
}

void uart_put_dec(int32_t value) {
  char buf[12]; // "-2147483648" + '\0'
  size_t pos = sizeof buf;
  buf[--pos] = '\0';

  // Negate as unsigned so INT32_MIN doesn't overflow.
  const bool negative = value < 0;
  uint32_t magnitude = negative ? (0U - (uint32_t)value) : (uint32_t)value;

  // Fill from the end. do/while so 0 prints "0".
  do {
    buf[--pos] = (char)('0' + (magnitude % 10U));
    magnitude /= 10U;
  } while (magnitude != 0U);

  if (negative) {
    buf[--pos] = '-';
  }
  uart_puts(&buf[pos]);
}

void uart_put_fixed(float value, uint32_t decimals) {
  char buf[16];
  if (fmt_fixed(buf, sizeof buf, value, decimals) == 0U) {
    uart_puts("?");
    return;
  }
  uart_puts(buf);
}
