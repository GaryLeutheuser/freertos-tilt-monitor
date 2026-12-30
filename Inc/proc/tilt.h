#ifndef ACCEL_TILT_H
#define ACCEL_TILT_H

#include <stdint.h>

// Tilt in degrees, (-180, 180], of the axis pair (a, b) about the third axis:
// atan2(a, b). E.g. roll about X is tilt_deg(y, z). Inputs are raw counts or
// sums of counts; only the ratio matters, so no scaling or dividing by N.
// Exact for |a|, |b| < 2^24 (float mantissa). (0, 0), e.g. free fall, gives 0.
float tilt_deg(int32_t a, int32_t b);

#endif
