#ifndef ACCEL_FMT_H
#define ACCEL_FMT_H

#include <stddef.h>
#include <stdint.h>

#define FMT_FIXED_MAX_DECIMALS 4U

// value as fixed point with `decimals` digits after the point (0..4), rounded
// half away from zero. Never prints "-0.0". Returns chars written (not
// counting '\0'), or 0 if buf is too small, decimals is too big, or
// value * 10^decimals doesn't fit in int32 (incl. NaN/inf).
size_t fmt_fixed(char *buf, size_t len, float value, uint32_t decimals);

#endif
