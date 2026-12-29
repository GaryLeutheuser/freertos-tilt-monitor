#ifndef ACCEL_UART_H
#define ACCEL_UART_H

#include <stdint.h>

void uart_init(void);
void uart_puts(const char *s);

// Prints value as 0x plus 8 lowercase hex digits.
void uart_put_hex32(uint32_t value);

// Signed decimal, no padding.
void uart_put_dec(int32_t value);

#endif
