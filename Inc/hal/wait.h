#ifndef ACCEL_WAIT_H
#define ACCEL_WAIT_H

#include <stdbool.h>
#include <stdint.h>

// Poll a register until (*reg & mask) is nonzero (want_set = true) or zero
// (want_set = false), or until timeout_ms has elapsed on board_millis().
// Returns true if the flag reached the wanted state, false on timeout.
//
// With mask covering several bits, want_set = true means "any bit set" and
// want_set = false means "all bits clear".
//
// This must NEVER be called before the scheduler starts or inside a critical
// section: it relies on the FreeRTOS tick advancing board_millis(), and with
// SysTick masked (or not yet started) the time never moves and you sit
// forever.
bool wait_flag(const volatile uint32_t *reg, uint32_t mask, bool want_set,
               uint32_t timeout_ms);

#endif
