#ifndef ACCEL_SPI_H
#define ACCEL_SPI_H

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

// SPI1 master, mode 3, 8 MHz. Caller handles chip select.
void spi1_init(void);

// Full-duplex transfer. tx can be NULL to send zeros, rx can be NULL to
// discard. Uses wait_flag() timeouts, so only call it once the scheduler is
// running. Returns false on timeout.
bool spi1_transfer(const uint8_t *tx, uint8_t *rx, size_t len);

#endif
