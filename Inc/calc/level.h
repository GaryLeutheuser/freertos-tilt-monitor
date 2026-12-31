#ifndef ACCEL_LEVEL_H
#define ACCEL_LEVEL_H

#include <stdint.h>

// LED duty for a tilt: 0 at <= 0 deg (and NaN), max_duty at >= full scale,
// squared in between so it looks even. Use -deg for the opposite LED.
uint16_t level_duty(float deg, float full_scale_deg, uint16_t max_duty);

#endif
