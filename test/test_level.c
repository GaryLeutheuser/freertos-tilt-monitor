#include "calc/level.h"
#include "unity.h"
#include <math.h>

#define FS 10.0f
#define MAX 1000U

void setUp(void) {}
void tearDown(void) {}

static void test_flat_and_negative_are_off(void) {
  TEST_ASSERT_EQUAL_UINT16(0U, level_duty(0.0f, FS, MAX));
  TEST_ASSERT_EQUAL_UINT16(0U, level_duty(-5.0f, FS, MAX));
}

static void test_full_scale_and_past_are_max(void) {
  TEST_ASSERT_EQUAL_UINT16(MAX, level_duty(FS, FS, MAX));
  TEST_ASSERT_EQUAL_UINT16(MAX, level_duty(45.0f, FS, MAX));
}

// Squared: half scale is a quarter of max.
static void test_squared_curve(void) {
  TEST_ASSERT_EQUAL_UINT16(250U, level_duty(5.0f, FS, MAX));
  TEST_ASSERT_EQUAL_UINT16(10U, level_duty(1.0f, FS, MAX));
  TEST_ASSERT_EQUAL_UINT16(810U, level_duty(9.0f, FS, MAX));
}

// Opposite LEDs: only one is ever lit.
static void test_opposite_leds(void) {
  TEST_ASSERT_EQUAL_UINT16(250U, level_duty(5.0f, FS, MAX));
  TEST_ASSERT_EQUAL_UINT16(0U, level_duty(-5.0f, FS, MAX));
}

static void test_per_led_max(void) {
  TEST_ASSERT_EQUAL_UINT16(150U, level_duty(5.0f, FS, 600U));
}

static void test_bad_inputs_are_off(void) {
  TEST_ASSERT_EQUAL_UINT16(0U, level_duty(NAN, FS, MAX));
  TEST_ASSERT_EQUAL_UINT16(0U, level_duty(5.0f, 0.0f, MAX));
  TEST_ASSERT_EQUAL_UINT16(0U, level_duty(5.0f, -FS, MAX));
}

int main(void) {
  UNITY_BEGIN();
  RUN_TEST(test_flat_and_negative_are_off);
  RUN_TEST(test_full_scale_and_past_are_max);
  RUN_TEST(test_squared_curve);
  RUN_TEST(test_opposite_leds);
  RUN_TEST(test_per_led_max);
  RUN_TEST(test_bad_inputs_are_off);
  return UNITY_END();
}
