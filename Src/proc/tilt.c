#include "proc/tilt.h"
#include <math.h>

#define DEG_PER_RAD 57.2957795f // 180 / pi

float tilt_deg(int32_t a, int32_t b) {
  // C11 7.12.4.4: atan2 range is [-pi, pi], and atan2(0, 0) is 0 in IEEE 754.
  return atan2f((float)a, (float)b) * DEG_PER_RAD;
}
