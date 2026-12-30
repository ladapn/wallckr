#include "Battery.h"
#include "RobotPackets.h"
#include "RobotPrinter.h"
#include <math.h>

namespace {
// There's no dedicated motor-current sensor on this hardware, only a
// high-side sensor for total robot current draw (see ICurrentSensor). 0
// would read as "zero current draw," which is misleading, so send an
// implausibly high mA value to signal "not measured" instead.
constexpr uint16_t MOTOR_CURRENT_NOT_MEASURED_mA = 0xFFFF;

// Round a filtered pack voltage (in mVDC) to the nearest uint16_t, clamping
// to [0, UINT16_MAX]. Uses lroundf directly rather than round_to_int()
// because int is 16-bit signed on AVR, where valid pack voltages up to
// UINT16_MAX would overflow.
uint16_t round_to_uint16(float value) {
  if (!(value > 0.0f)) {
    return 0;
  }
  if (value >= static_cast<float>(UINT16_MAX)) {
    return UINT16_MAX;
  }
  return static_cast<uint16_t>(lroundf(value));
}
} // namespace

bool Battery::is_ok(uint32_t current_millis) {
  auto raw_mVDC = battery_sensor.get_battery_voltage_mVDC();
  float filtered_mVDC = voltage_filter.next(static_cast<float>(raw_mVDC));
  auto battery_voltage_mVDC = round_to_uint16(filtered_mVDC);

  StatusPacket status_data(current_millis, battery_voltage_mVDC,
                           current_sensor.get_current_mA(),
                           MOTOR_CURRENT_NOT_MEASURED_mA);

  battery_printer.print(status_data);

  if (battery_dead) {
    if (battery_voltage_mVDC >
        (cutoff_mVDC + hysteresis_mVDC)) // Add some hysteresis
    {
      battery_dead = false;
      return true;
    }

    return false;
  }

  if (battery_voltage_mVDC <= cutoff_mVDC) {
    battery_dead = true;
    return false;
  }

  return true;
}
