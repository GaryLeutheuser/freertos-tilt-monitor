#ifndef ACCEL_UART_H
#define ACCEL_UART_H

#include <stdint.h>

void uart_init(void);
void uart_puts(const char *s);

// Prints value as 0x plus 8 lowercase hex digits.
void uart_put_hex32(uint32_t value);

// Signed decimal, no padding.
void uart_put_dec(int32_t value);

// Fixed point, see fmt_fixed(). Prints "?" if it can't format it.
void uart_put_fixed(float value, uint32_t decimals);

#endif
