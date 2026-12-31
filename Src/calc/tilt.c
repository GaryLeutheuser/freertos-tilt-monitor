#include "calc/tilt.h"
#include <math.h>

#define DEG_PER_RAD 57.2957795f // 180 / pi

float tilt_roll_deg(int32_t a, int32_t b) {
  // atan2 range is [-pi, pi] (C11 7.12.4.4).
  return atan2f((float)a, (float)b) * DEG_PER_RAD;
}

float tilt_pitch_deg(int32_t x, int32_t y, int32_t z) {
  // Square in float: a 10-sample sum squared overflows int32.
  const float fy = (float)y;
  const float fz = (float)z;
  // Builtin since -ffreestanding disables them; one VSQRT with -fno-math-errno.
  const float yz = __builtin_sqrtf((fy * fy) + (fz * fz));
  return atan2f(-(float)x, yz) * DEG_PER_RAD;
}
