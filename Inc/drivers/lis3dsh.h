#ifndef ACCEL_LIS3DSH_H
#define ACCEL_LIS3DSH_H

#include <stdint.h>

typedef enum {
  LIS3DSH_OK = 0,
  LIS3DSH_ERR_BUS,    // SPI timeout
  LIS3DSH_ERR_ID,     // bad WHO_AM_I
  LIS3DSH_ERR_VERIFY, // register readback mismatch
} lis3dsh_status_t;

typedef struct {
  int16_t x, y, z;
} lis3dsh_sample_t;

// 0.06 mg per count at +-2 g (datasheet Table 3).
#define LIS3DSH_UG_PER_COUNT 60

// 100 Hz, +-2 g, data-ready on INT1 (PE0). Call spi1_init() first, and call
// this from a task since it uses spi1_transfer().
lis3dsh_status_t lis3dsh_init(void);

// Raw counts for all three axes from the same sample.
lis3dsh_status_t lis3dsh_read_xyz(lis3dsh_sample_t *sample);

#endif
