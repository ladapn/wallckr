#include "../../common/stop_simavr.h"
#include "Fixed16.h"
#include <unity.h>

void setUp(void) {
  // set stuff up here
}

void tearDown(void) {
  // clean stuff up here
}

void test_whole_number_is_sixteen_sixteenths(void) {
  TEST_ASSERT_EQUAL(16, Fixed16(1).sixteenths());
  TEST_ASSERT_EQUAL(-48, Fixed16(-3).sixteenths());
  TEST_ASSERT_EQUAL(0, Fixed16().sixteenths());
}

void test_whole_number_beyond_16_bit_int_does_not_overflow(void) {
  // 3000 * 16 = 48000 overflows a 16-bit int, as on the Mega
  TEST_ASSERT_EQUAL_INT32(48000, Fixed16(3000).sixteenths());
}

void test_add_subtract_negate(void) {
  const Fixed16 a = Fixed16::from_sixteenths(40); // 2.5
  const Fixed16 b = Fixed16::from_sixteenths(4);  // 0.25

  TEST_ASSERT_EQUAL(44, (a + b).sixteenths());
  TEST_ASSERT_EQUAL(36, (a - b).sixteenths());
  TEST_ASSERT_EQUAL(-40, (-a).sixteenths());
  TEST_ASSERT_EQUAL(40 + 80 * 16, (a + 80).sixteenths()); // int promoted
}

void test_multiply_exact(void) {
  const Fixed16 gain = Fixed16::from_sixteenths(40); // 2.5

  TEST_ASSERT_EQUAL(200, (gain * 5).sixteenths());   // 12.5
  TEST_ASSERT_EQUAL(-200, (gain * -5).sixteenths()); // -12.5
}

void test_multiply_rounds_symmetrically_around_zero(void) {
  // 1/16 * 1/2 = 1/32, exactly half a step: rounds away from zero both ways
  const Fixed16 sixteenth = Fixed16::from_sixteenths(1);
  const Fixed16 half = Fixed16::from_sixteenths(8);

  TEST_ASSERT_EQUAL(1, (sixteenth * half).sixteenths());
  TEST_ASSERT_EQUAL(-1, (-sixteenth * half).sixteenths());

  // 1/16 * 1/4 = 1/64, a quarter of a step: rounds to zero both ways
  const Fixed16 quarter = Fixed16::from_sixteenths(4);
  TEST_ASSERT_EQUAL(0, (sixteenth * quarter).sixteenths());
  TEST_ASSERT_EQUAL(0, (-sixteenth * quarter).sixteenths());

  // 3/16 * 1/4 = 3/64, three quarters of a step: rounds to one step
  const Fixed16 three_sixteenths = Fixed16::from_sixteenths(3);
  TEST_ASSERT_EQUAL(1, (three_sixteenths * quarter).sixteenths());
  TEST_ASSERT_EQUAL(-1, (-three_sixteenths * quarter).sixteenths());
}

void test_comparisons(void) {
  const Fixed16 a = Fixed16::from_sixteenths(33); // 2.0625
  const Fixed16 b = 2;

  TEST_ASSERT_TRUE(a > b);
  TEST_ASSERT_TRUE(b < a);
  TEST_ASSERT_TRUE(a >= b);
  TEST_ASSERT_TRUE(b <= a);
  TEST_ASSERT_TRUE(a != b);
  TEST_ASSERT_TRUE(b == Fixed16::from_sixteenths(32));
  TEST_ASSERT_TRUE(-a < -b);
}

void test_round_to_int(void) {
  TEST_ASSERT_EQUAL(3, round_to_int(Fixed16::from_sixteenths(40)));   // 2.5
  TEST_ASSERT_EQUAL(-3, round_to_int(Fixed16::from_sixteenths(-40))); // -2.5
  TEST_ASSERT_EQUAL(2, round_to_int(Fixed16::from_sixteenths(39)));
  TEST_ASSERT_EQUAL(-2, round_to_int(Fixed16::from_sixteenths(-39)));
  TEST_ASSERT_EQUAL(7, round_to_int(Fixed16(7)));
}

int main(int argc, char **argv) {
  UNITY_BEGIN();

  RUN_TEST(test_whole_number_is_sixteen_sixteenths);
  RUN_TEST(test_whole_number_beyond_16_bit_int_does_not_overflow);
  RUN_TEST(test_add_subtract_negate);
  RUN_TEST(test_multiply_exact);
  RUN_TEST(test_multiply_rounds_symmetrically_around_zero);
  RUN_TEST(test_comparisons);
  RUN_TEST(test_round_to_int);

  UNITY_END();

  stop_simavr();

  return 0;
}
