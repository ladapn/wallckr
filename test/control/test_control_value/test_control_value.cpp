#include "../../common/stop_simavr.h"
#include "ControlValue.h"
#include <unity.h>

void setUp(void) {
  // set stuff up here
}

void tearDown(void) {
  // clean stuff up here
}

void test_round_to_int_rounds_to_nearest(void) {
  TEST_ASSERT_EQUAL(2, round_to_int(2.4f));
  TEST_ASSERT_EQUAL(3, round_to_int(2.6f));
  TEST_ASSERT_EQUAL(-2, round_to_int(-2.4f));
  TEST_ASSERT_EQUAL(-3, round_to_int(-2.6f));
}

void test_round_to_int_rounds_halves_away_from_zero(void) {
  TEST_ASSERT_EQUAL(3, round_to_int(2.5f));
  TEST_ASSERT_EQUAL(-3, round_to_int(-2.5f));
}

void test_round_to_int_just_below_half_rounds_down(void) {
  // Largest float below 0.5. Adding 0.5f and truncating would give 1 here,
  // because 0.49999997f + 0.5f rounds up to exactly 1.0f.
  TEST_ASSERT_EQUAL(0, round_to_int(0.49999997f));
  TEST_ASSERT_EQUAL(0, round_to_int(-0.49999997f));
}

void test_round_to_int_passes_int_through(void) {
  TEST_ASSERT_EQUAL(7, round_to_int(7));
  TEST_ASSERT_EQUAL(-7, round_to_int(-7));
}

int main(int argc, char **argv) {
  UNITY_BEGIN();

  RUN_TEST(test_round_to_int_rounds_to_nearest);
  RUN_TEST(test_round_to_int_rounds_halves_away_from_zero);
  RUN_TEST(test_round_to_int_just_below_half_rounds_down);
  RUN_TEST(test_round_to_int_passes_int_through);

  UNITY_END();

  stop_simavr();

  return 0;
}
