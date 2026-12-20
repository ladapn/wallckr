#ifndef FIXED16_H
#define FIXED16_H

#include <stdint.h>

/**
 * Signed fixed-point number with a resolution of 1/16 (4 fractional bits).
 *
 * The raw value is stored in 32 bits, so the range is about +-134 million,
 * far more than any distance, gain or servo angle here. The limit that does
 * matter is multiplication: the product of the two raw values has to fit in
 * 32 bits, i.e. |a * b| has to stay below about 8 million.
 *
 * Values convert implicitly from int, so whole-number constants and integer
 * measurements can be passed where a Fixed16 is expected. Converting back to
 * int is explicit, via round_to_int().
 */
class Fixed16 {
public:
  static constexpr int FRACTIONAL_BITS = 4;
  static constexpr int32_t ONE = static_cast<int32_t>(1) << FRACTIONAL_BITS;

  constexpr Fixed16() : m_raw(0) {}
  /**
   * Construct from a whole number. Deliberately implicit, so that the generic
   * control code (Regulator, AutoSteering) can take whole-number constants and
   * integer measurements as it does for int and float.
   * @param[in] value whole number
   */
  // cppcheck-suppress noExplicitConstructor
  constexpr Fixed16(int value) : m_raw(static_cast<int32_t>(value) * ONE) {}

  /**
   * Construct from a number of sixteenths, e.g. from_sixteenths(40) is 2.5
   * @param[in] sixteenths value in units of 1/16
   * @return fixed-point value
   */
  static constexpr Fixed16 from_sixteenths(int32_t sixteenths) {
    return Fixed16(sixteenths, RawTag());
  }

  /**
   * @return value in units of 1/16
   */
  constexpr int32_t sixteenths() const { return m_raw; }

  friend constexpr Fixed16 operator+(Fixed16 a, Fixed16 b) {
    return from_sixteenths(a.m_raw + b.m_raw);
  }
  friend constexpr Fixed16 operator-(Fixed16 a, Fixed16 b) {
    return from_sixteenths(a.m_raw - b.m_raw);
  }
  friend constexpr Fixed16 operator-(Fixed16 a) {
    return from_sixteenths(-a.m_raw);
  }
  /**
   * Multiply, rounding the result to the nearest 1/16, halves away from zero
   */
  friend constexpr Fixed16 operator*(Fixed16 a, Fixed16 b) {
    return from_sixteenths(divide_rounded(a.m_raw * b.m_raw, ONE));
  }

  friend constexpr bool operator==(Fixed16 a, Fixed16 b) {
    return a.m_raw == b.m_raw;
  }
  friend constexpr bool operator!=(Fixed16 a, Fixed16 b) {
    return a.m_raw != b.m_raw;
  }
  friend constexpr bool operator<(Fixed16 a, Fixed16 b) {
    return a.m_raw < b.m_raw;
  }
  friend constexpr bool operator>(Fixed16 a, Fixed16 b) {
    return a.m_raw > b.m_raw;
  }
  friend constexpr bool operator<=(Fixed16 a, Fixed16 b) {
    return a.m_raw <= b.m_raw;
  }
  friend constexpr bool operator>=(Fixed16 a, Fixed16 b) {
    return a.m_raw >= b.m_raw;
  }

  /**
   * Round to the nearest whole number, halves away from zero
   * @param[in] value value to round
   * @return nearest whole number
   */
  friend constexpr int round_to_int(Fixed16 value) {
    return static_cast<int>(divide_rounded(value.m_raw, ONE));
  }

private:
  struct RawTag {};
  constexpr Fixed16(int32_t raw, RawTag) : m_raw(raw) {}

  // Division rounding halves away from zero, so that rounding is symmetric
  // around zero (an arithmetic shift would always round toward -infinity).
  static constexpr int32_t divide_rounded(int32_t value, int32_t divisor) {
    return value >= 0 ? (value + divisor / 2) / divisor
                      : -((-value + divisor / 2) / divisor);
  }

  int32_t m_raw;
};

#endif // FIXED16_H
