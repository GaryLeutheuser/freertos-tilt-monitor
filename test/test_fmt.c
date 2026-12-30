#include "unity.h"
#include "util/fmt.h"
#include <math.h>

static char buf[32];

void setUp(void) { buf[0] = '\0'; }
void tearDown(void) {}

#define CHECK(expected, value, decimals)                                       \
  do {                                                                         \
    TEST_ASSERT_EQUAL_size_t(sizeof(expected) - 1U,                            \
                             fmt_fixed(buf, sizeof buf, (value), (decimals))); \
    TEST_ASSERT_EQUAL_STRING((expected), buf);                                 \
  } while (0)

static void test_basic(void) {
  CHECK("12.3", 12.3f, 1U);
  CHECK("-12.3", -12.3f, 1U);
  CHECK("0.0", 0.0f, 1U);
  CHECK("180.00", 180.0f, 2U);
}

static void test_zero_decimals_has_no_point(void) {
  CHECK("42", 42.0f, 0U);
  CHECK("-7", -7.0f, 0U);
}

static void test_leading_frac_zeros(void) {
  CHECK("1.05", 1.05f, 2U);
  CHECK("-0.0010", -0.001f, 4U);
}

static void test_rounds_half_away(void) {
  CHECK("1.3", 1.25f, 1U); // 1.25 is exact in float
  CHECK("-1.3", -1.25f, 1U);
  CHECK("10.0", 9.96f, 1U); // carry into int part
}

static void test_no_negative_zero(void) {
  CHECK("0.0", -0.04f, 1U);
  CHECK("0", -0.4f, 0U);
}

static void test_small_negative_keeps_sign(void) {
  CHECK("-0.5", -0.5f, 1U);
}

static void test_rejects(void) {
  TEST_ASSERT_EQUAL_size_t(0U, fmt_fixed(buf, sizeof buf, 1.0f, 5U));
  TEST_ASSERT_EQUAL_size_t(0U, fmt_fixed(buf, sizeof buf, 3.0e9f, 0U));
  TEST_ASSERT_EQUAL_size_t(0U, fmt_fixed(buf, sizeof buf, 300000.0f, 4U));
  TEST_ASSERT_EQUAL_size_t(0U, fmt_fixed(buf, sizeof buf, NAN, 1U));
  TEST_ASSERT_EQUAL_size_t(0U, fmt_fixed(buf, sizeof buf, INFINITY, 1U));
}

static void test_buffer_exact_fit(void) {
  char small[5]; // "12.3" + '\0'
  TEST_ASSERT_EQUAL_size_t(4U, fmt_fixed(small, sizeof small, 12.3f, 1U));
  TEST_ASSERT_EQUAL_STRING("12.3", small);
  TEST_ASSERT_EQUAL_size_t(0U, fmt_fixed(small, 4U, 12.3f, 1U));
}

int main(void) {
  UNITY_BEGIN();
  RUN_TEST(test_basic);
  RUN_TEST(test_zero_decimals_has_no_point);
  RUN_TEST(test_leading_frac_zeros);
  RUN_TEST(test_rounds_half_away);
  RUN_TEST(test_no_negative_zero);
  RUN_TEST(test_small_negative_keeps_sign);
  RUN_TEST(test_rejects);
  RUN_TEST(test_buffer_exact_fit);
  return UNITY_END();
}
