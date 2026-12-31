#include "calc/tilt.h"
#include "unity.h"

// 1 g at +-2 g is ~16667 counts (0.06 mg/count).
#define ONE_G 16667
#define TOL 0.01f

void setUp(void) {}
void tearDown(void) {}

static void test_flat_is_zero(void) {
  TEST_ASSERT_FLOAT_WITHIN(TOL, 0.0f, tilt_roll_deg(0, ONE_G));
}

static void test_quarter_turns(void) {
  TEST_ASSERT_FLOAT_WITHIN(TOL, 90.0f, tilt_roll_deg(ONE_G, 0));
  TEST_ASSERT_FLOAT_WITHIN(TOL, -90.0f, tilt_roll_deg(-ONE_G, 0));
}

static void test_upside_down(void) {
  TEST_ASSERT_FLOAT_WITHIN(TOL, 180.0f, tilt_roll_deg(0, -ONE_G));
}

static void test_45_both_ways(void) {
  TEST_ASSERT_FLOAT_WITHIN(TOL, 45.0f, tilt_roll_deg(ONE_G, ONE_G));
  TEST_ASSERT_FLOAT_WITHIN(TOL, -45.0f, tilt_roll_deg(-ONE_G, ONE_G));
  TEST_ASSERT_FLOAT_WITHIN(TOL, 135.0f, tilt_roll_deg(ONE_G, -ONE_G));
  TEST_ASSERT_FLOAT_WITHIN(TOL, -135.0f, tilt_roll_deg(-ONE_G, -ONE_G));
}

// 30 deg: (sin, cos) * 1 g.
static void test_30(void) {
  TEST_ASSERT_FLOAT_WITHIN(TOL, 30.0f, tilt_roll_deg(8334, 14434));
}

// Only the ratio matters: 960 mg reads the same as 1000 mg.
static void test_scale_cancels(void) {
  const float full = tilt_roll_deg(8334, 14434);
  const float low = tilt_roll_deg(8334 * 96 / 100, 14434 * 96 / 100);
  TEST_ASSERT_FLOAT_WITHIN(TOL, full, low);
}

// Sum of 10 samples gives the same angle as one.
static void test_sum_of_ten(void) {
  TEST_ASSERT_FLOAT_WITHIN(TOL, 30.0f, tilt_roll_deg(8334 * 10, 14434 * 10));
}

static void test_free_fall_is_zero(void) {
  TEST_ASSERT_FLOAT_WITHIN(TOL, 0.0f, tilt_roll_deg(0, 0));
}

// Pitch: x carries -sin(pitch).
static void test_pitch_flat_is_zero(void) {
  TEST_ASSERT_FLOAT_WITHIN(TOL, 0.0f, tilt_pitch_deg(0, 0, ONE_G));
}

static void test_pitch_quarter_turns(void) {
  TEST_ASSERT_FLOAT_WITHIN(TOL, -90.0f, tilt_pitch_deg(ONE_G, 0, 0));
  TEST_ASSERT_FLOAT_WITHIN(TOL, 90.0f, tilt_pitch_deg(-ONE_G, 0, 0));
}

// 30 deg pitch: x = -sin30, z = cos30.
static void test_pitch_30(void) {
  TEST_ASSERT_FLOAT_WITHIN(TOL, 30.0f, tilt_pitch_deg(-8334, 0, 14434));
}

// Pitch 30, roll 45 together (AN3461 eq. 24): x = -sin30,
// y = cos30 sin45, z = cos30 cos45. Each angle comes back on its own.
static void test_pitch_and_roll_together(void) {
  const int32_t x = -8334;
  const int32_t y = 10206;
  const int32_t z = 10206;
  TEST_ASSERT_FLOAT_WITHIN(TOL, 30.0f, tilt_pitch_deg(x, y, z));
  TEST_ASSERT_FLOAT_WITHIN(TOL, 45.0f, tilt_roll_deg(y, z));
}

// Upside down is still 0 pitch: only roll sees it.
static void test_pitch_upside_down_is_zero(void) {
  TEST_ASSERT_FLOAT_WITHIN(TOL, 0.0f, tilt_pitch_deg(0, 0, -ONE_G));
}

// 10-sample sums, so the squares are way past int32.
static void test_pitch_sum_of_ten(void) {
  TEST_ASSERT_FLOAT_WITHIN(TOL, 30.0f,
                           tilt_pitch_deg(-8334 * 10, 0, 14434 * 10));
}

static void test_pitch_free_fall_is_zero(void) {
  TEST_ASSERT_FLOAT_WITHIN(TOL, 0.0f, tilt_pitch_deg(0, 0, 0));
}

int main(void) {
  UNITY_BEGIN();
  RUN_TEST(test_flat_is_zero);
  RUN_TEST(test_quarter_turns);
  RUN_TEST(test_upside_down);
  RUN_TEST(test_45_both_ways);
  RUN_TEST(test_30);
  RUN_TEST(test_scale_cancels);
  RUN_TEST(test_sum_of_ten);
  RUN_TEST(test_free_fall_is_zero);
  RUN_TEST(test_pitch_flat_is_zero);
  RUN_TEST(test_pitch_quarter_turns);
  RUN_TEST(test_pitch_30);
  RUN_TEST(test_pitch_and_roll_together);
  RUN_TEST(test_pitch_upside_down_is_zero);
  RUN_TEST(test_pitch_sum_of_ten);
  RUN_TEST(test_pitch_free_fall_is_zero);
  return UNITY_END();
}
