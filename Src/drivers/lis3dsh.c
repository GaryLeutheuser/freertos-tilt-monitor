#include "drivers/lis3dsh.h"
#include "board.h"
#include "hal/spi.h"
#include <stdbool.h>
#include <stddef.h>

#define REG_WHO_AM_I 0x0Fu
#define REG_CTRL_REG4 0x20u
#define REG_CTRL_REG3 0x23u
#define REG_CTRL_REG5 0x24u
#define REG_CTRL_REG6 0x25u
#define REG_OUT_X_L 0x28u // through OUT_Z_H at 0x2D

#define WHO_AM_I_VALUE 0x3Fu

#define SPI_READ 0x80u

// 100 Hz, block data update, X/Y/Z on.
#define CTRL4_ODR_100HZ (0x6u << 4)
#define CTRL4_BDU (1u << 3)
#define CTRL4_XYZ_EN 0x07u
#define CTRL4_VALUE (CTRL4_ODR_100HZ | CTRL4_BDU | CTRL4_XYZ_EN)

// 50 Hz anti-alias filter, +-2 g. TODO: revisit filter/ODR for vibration.
#define CTRL5_VALUE (0x3u << 6)

// Address auto-increment for burst reads.
#define CTRL6_VALUE (1u << 4)

// Data-ready on INT1, active high. Measured: INT1 drops briefly before each
// new sample whether we read or not, so every sample gives a rising edge.
#define CTRL3_VALUE ((1u << 7) | (1u << 6) | (1u << 3))

static bool transact(const uint8_t *tx, uint8_t *rx, size_t len) {
  board_accel_cs(true);
  const bool ok = spi1_transfer(tx, rx, len);
  board_accel_cs(false);
  return ok;
}

static bool read_reg(uint8_t reg, uint8_t *value) {
  const uint8_t tx[2] = {(uint8_t)(SPI_READ | reg), 0U};
  uint8_t rx[2];
  if (!transact(tx, rx, sizeof tx)) {
    return false;
  }
  *value = rx[1];
  return true;
}

static bool write_reg(uint8_t reg, uint8_t value) {
  const uint8_t tx[2] = {reg, value};
  return transact(tx, NULL, sizeof tx);
}

lis3dsh_status_t lis3dsh_init(void) {
  uint8_t id = 0U;
  if (!read_reg(REG_WHO_AM_I, &id)) {
    return LIS3DSH_ERR_BUS;
  }
  if (id != WHO_AM_I_VALUE) {
    return LIS3DSH_ERR_ID;
  }

  // Write everything: the sensor doesn't reset with the MCU. Data-ready last.
  if (!write_reg(REG_CTRL_REG4, CTRL4_VALUE) ||
      !write_reg(REG_CTRL_REG5, CTRL5_VALUE) ||
      !write_reg(REG_CTRL_REG6, CTRL6_VALUE) ||
      !write_reg(REG_CTRL_REG3, CTRL3_VALUE)) {
    return LIS3DSH_ERR_BUS;
  }

  // Read one back to check MOSI (WHO_AM_I only checks MISO).
  uint8_t ctrl4 = 0U;
  if (!read_reg(REG_CTRL_REG4, &ctrl4)) {
    return LIS3DSH_ERR_BUS;
  }
  if (ctrl4 != CTRL4_VALUE) {
    return LIS3DSH_ERR_VERIFY;
  }
  return LIS3DSH_OK;
}

lis3dsh_status_t lis3dsh_read_xyz(lis3dsh_sample_t *sample) {
  uint8_t tx[7] = {(uint8_t)(SPI_READ | REG_OUT_X_L)};
  uint8_t rx[7];
  if (!transact(tx, rx, sizeof tx)) {
    return LIS3DSH_ERR_BUS;
  }

  // Little endian, two's complement.
  int16_t xyz[3];
  for (size_t axis = 0U; axis < 3U; axis++) {
    const uint8_t lo = rx[1U + (2U * axis)];
    const uint8_t hi = rx[2U + (2U * axis)];
    xyz[axis] = (int16_t)(uint16_t)(((uint16_t)hi << 8) | lo);
  }

  sample->x = xyz[0];
  sample->y = xyz[1];
  sample->z = xyz[2];

  return LIS3DSH_OK;
}
