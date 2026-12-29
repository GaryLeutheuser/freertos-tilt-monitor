#include "hal/spi.h"
#include "hal/wait.h"
#include "stm32f4xx.h"

// A byte takes ~1 us, this is just to catch a dead peripheral.
#define SPI_BYTE_TIMEOUT_MS 2u

void spi1_init(void) {
  RCC->APB2ENR |= RCC_APB2ENR_SPI1EN;
  // Errata 2.2.13
  __DSB();

  // Master, mode 3, software NSS. SSI has to be set or we get a MODF fault.
  // BR = 0: 16 MHz / 2 = 8 MHz (LIS3DSH max is 10 MHz).
  SPI1->CR1 = SPI_CR1_MSTR | SPI_CR1_SSM | SPI_CR1_SSI | SPI_CR1_CPOL |
              SPI_CR1_CPHA;
  SPI1->CR1 |= SPI_CR1_SPE;
}

bool spi1_transfer(const uint8_t *tx, uint8_t *rx, size_t len) {
  // Clear out any stale byte / OVR from an earlier failed transfer.
  (void)SPI1->DR;
  (void)SPI1->SR;

  for (size_t i = 0U; i < len; i++) {
    if (!wait_flag(&SPI1->SR, SPI_SR_TXE, true, SPI_BYTE_TIMEOUT_MS)) {
      return false;
    }
    SPI1->DR = (tx != NULL) ? tx[i] : 0U;

    // RXNE, not TXE, means the byte is actually done.
    if (!wait_flag(&SPI1->SR, SPI_SR_RXNE, true, SPI_BYTE_TIMEOUT_MS)) {
      return false;
    }
    const uint8_t byte = (uint8_t)SPI1->DR;
    if (rx != NULL) {
      rx[i] = byte;
    }
  }
  return true;
}
