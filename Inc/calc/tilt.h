#ifndef ACCEL_TILT_H
#define ACCEL_TILT_H

#include <stdint.h>

// Roll in deg, (-180, 180]: atan2(a, b), call as (y, z). Raw counts or sums,
// only the ratio matters. (0, 0) gives 0.
float tilt_roll_deg(int32_t a, int32_t b);

// Pitch in deg, [-90, 90]: atan2(-x, sqrt(y^2 + z^2)) (AN3461 eq. 26).
// Same inputs as roll. All 0 gives 0.
float tilt_pitch_deg(int32_t x, int32_t y, int32_t z);

#endif
