#include "../../common/stop_simavr.h"
#include "ExpFilter.h"
#include <unity.h>

void setUp(void) {
  // set stuff up here
}

void tearDown(void) {
  // clean stuff up here
}

// Encapsulate ASSERT_EQUAL macros to function with different argument types so
// that overloading can be used to select the macros
void test_assert_equal(int expected, int actual) {
  TEST_ASSERT_EQUAL(expected, actual);
}

void test_assert_equal(float expected, float actual) {
  // TEST_ASSERT_EQUAL_FLOAT computes delta (epsilon) on the fly: expected *
  // 0.00001
  TEST_ASSERT_EQUAL_FLOAT(expected, actual);
}

template <int N, typename T>
void test_step(const T input[], const T expected[], unsigned len) {
  ExpFilter<T, N> filter;
  for (unsigned i = 0; i < len; i++) {
    auto out = filter.next(input[i]);

    test_assert_equal(expected[i], out);
  }
}

void test_step_N_4_int(void) {
  constexpr int FILTER_N = 4;
  const int input[] = {0,   0,   0,   0,   100, 100, 100, 100, 100, 100,
                       100, 100, 100, 100, 100, 100, 100, 100, 100};
  const int expected[] = {0,  0,  0,  0,  25, 43, 57, 67, 75, 81,
                          85, 88, 91, 93, 94, 95, 96, 97, 97};

  test_step<FILTER_N>(input, expected, sizeof(input) / sizeof(input[0]));
}

void test_step_N_4_float(void) {
  constexpr int FILTER_N = 4;
  const float input[] = {0,   0,   0,   0,   100, 100, 100, 100, 100, 100,
                         100, 100, 100, 100, 100, 100, 100, 100, 100};
  const float expected[] = {0,
                            0,
                            0,
                            0,
                            25,
                            43.75,
                            57.8125,
                            68.359375,
                            76.26953125,
                            82.2021484375,
                            86.651611328125,
                            89.9887084960938,
                            92.4915313720703,
                            94.3686485290527,
                            95.7764863967896,
                            96.8323647975922,
                            97.6242735981941,
                            98.2182051986456,
                            98.6636538989842};

  test_step<FILTER_N>(input, expected, sizeof(input) / sizeof(input[0]));
}

void test_step_N_10_int(void) {
  constexpr int FILTER_N = 10;
  const int input[] = {0,   0,   0,   0,   100, 100, 100, 100, 100, 100,
                       100, 100, 100, 100, 100, 100, 100, 100, 100};
  const int expected[] = {0,  0,  0,  0,  10, 19, 27, 34, 40, 46,
                          51, 55, 59, 63, 66, 69, 72, 74, 76};

  test_step<FILTER_N>(input, expected, sizeof(input) / sizeof(input[0]));
}

void test_step_N_10_float(void) {
  constexpr int FILTER_N = 10;
  const float input[] = {0,   0,   0,   0,   100, 100, 100, 100, 100, 100,
                         100, 100, 100, 100, 100, 100, 100, 100, 100};
  const float expected[] = {0,
                            0,
                            0,
                            0,
                            10,
                            19,
                            27.1,
                            34.39,
                            40.951,
                            46.8559,
                            52.17031,
                            56.953279,
                            61.2579511,
                            65.13215599,
                            68.618940391,
                            71.7570463519,
                            74.58134171671,
                            77.123207545039,
                            79.4108867905351};

  test_step<FILTER_N>(input, expected, sizeof(input) / sizeof(input[0]));
}

// The int filter truncates (3 * state + input) / 4 toward zero. While its
// output moves away from zero, it stops moving once the remaining gap to the
// input is smaller than N, so it can settle up to N - 1 short of the input.
// (Moving toward zero, the truncation helps and it reaches the input.) The
// float filter has no such dead band.
void test_int_filter_stalls_short_of_target_float_does_not(void) {
  constexpr int FILTER_N = 4;
  const int TARGET = 15;
  const int SETTLE_STEPS = 100;
  ExpFilter<int, FILTER_N> int_filter;
  ExpFilter<float, FILTER_N> float_filter;
  int_filter.next(0);
  float_filter.next(0);

  int int_out = 0;
  float float_out = 0;
  for (int i = 0; i < SETTLE_STEPS; i++) {
    int_out = int_filter.next(TARGET);
    float_out = float_filter.next(TARGET);
  }

  TEST_ASSERT_EQUAL(TARGET - (FILTER_N - 1), int_out);
  TEST_ASSERT_EQUAL_FLOAT(TARGET, float_out);
}

int main(int argc, char **argv) {
  UNITY_BEGIN();

  RUN_TEST(test_step_N_4_int);
  RUN_TEST(test_step_N_4_float);
  RUN_TEST(test_step_N_10_int);
  RUN_TEST(test_step_N_10_float);
  RUN_TEST(test_int_filter_stalls_short_of_target_float_does_not);

  UNITY_END();

  stop_simavr();

  return 0;
}
