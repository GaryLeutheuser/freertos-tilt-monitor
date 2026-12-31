#include "calc/level.h"

uint16_t level_duty(float deg, float full_scale_deg, uint16_t max_duty) {
  // Negated so NaN fails too.
  if (!(deg > 0.0f && full_scale_deg > 0.0f)) {
    return 0U;
  }
  if (deg >= full_scale_deg) {
    return max_duty;
  }

  // t is in (0, 1), so the cast is in range.
  const float t = deg / full_scale_deg;
  return (uint16_t)((t * t * (float)max_duty) + 0.5f);
}
