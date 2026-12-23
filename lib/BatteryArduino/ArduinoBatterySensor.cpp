/* SPDX-License-Identifier: MIT */

#include "ArduinoBatterySensor.h"
#include <Arduino.h>

uint16_t ArduinoBatterySensor::get_battery_voltage_adc() {
  return analogRead(SNS_BATTERY_VLTG_PIN);
}

uint16_t ArduinoBatterySensor::get_battery_voltage_mVDC() {
  // static cast to uint32_t to avoid overflow during multiplication
  uint32_t battery_mVDC =
      static_cast<uint32_t>(analogRead(SNS_BATTERY_VLTG_PIN)) *
      ADC_REFERENCE_mV * divider_factor / ADC_MAX;
  // A full-scale reading is 80 V behind the 1/16 divider; limit it rather than
  // let it wrap around to a plausible voltage
  return battery_mVDC > UINT16_MAX ? UINT16_MAX : battery_mVDC;
}
