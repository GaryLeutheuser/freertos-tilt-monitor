#include "util/fmt.h"
#include <stdbool.h>

// Largest float below 2^31, so the int32 cast below is defined (C11 6.3.1.4).
#define INT32_SAFE_MAX 2147483520.0f

size_t fmt_fixed(char *buf, size_t len, float value, uint32_t decimals) {
  static const uint32_t pow10[] = {1U, 10U, 100U, 1000U, 10000U};
  if (decimals > FMT_FIXED_MAX_DECIMALS) {
    return 0U;
  }

  float scaled = value * (float)pow10[decimals];
  scaled += (scaled < 0.0f) ? -0.5f : 0.5f;
  // Negated compare so NaN fails too.
  if (!(scaled > -INT32_SAFE_MAX && scaled < INT32_SAFE_MAX)) {
    return 0U;
  }
  // Cast truncates toward zero, so with the +-0.5 above it rounds.
  const int32_t fixed = (int32_t)scaled;

  // Sign from the rounded value, so -0.04 at 1 decimal is "0.0".
  const bool negative = fixed < 0;
  uint32_t magnitude = negative ? (0U - (uint32_t)fixed) : (uint32_t)fixed;

  // Fill backwards: frac digits, point, int digits, sign.
  char tmp[16]; // "-214748.3647" worst case
  size_t pos = sizeof tmp;
  for (uint32_t i = 0U; i < decimals; i++) {
    tmp[--pos] = (char)('0' + (magnitude % 10U));
    magnitude /= 10U;
  }
  if (decimals > 0U) {
    tmp[--pos] = '.';
  }
  do {
    tmp[--pos] = (char)('0' + (magnitude % 10U));
    magnitude /= 10U;
  } while (magnitude != 0U);
  if (negative) {
    tmp[--pos] = '-';
  }

  const size_t n = sizeof tmp - pos;
  if (n + 1U > len) {
    return 0U;
  }
  for (size_t i = 0U; i < n; i++) {
    buf[i] = tmp[pos + i];
  }
  buf[n] = '\0';
  return n;
}
