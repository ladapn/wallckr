#include "../../common/stop_simavr.h"
#include "Battery.h"
#include "ExpFilter.h"
#include "IRobotIOStream.h"
#include "RobotPackets.h"
#include "RobotPrinter.h"
#include <unity.h>

namespace {
// Stub battery sensor with a settable voltage reading, so tests can
// simulate the pack draining/recovering without real hardware.
class StubBatterySensor : public IBatterySensor {
public:
  uint16_t voltage_mVDC = 0;
  uint16_t get_battery_voltage_adc() override { return 0; }
  uint16_t get_battery_voltage_mVDC() override { return voltage_mVDC; }
};

// Stub current sensor with a settable mA reading.
class StubCurrentSensor : public ICurrentSensor {
public:
  uint16_t current_mA = 0;
  uint16_t get_current_mA() override { return current_mA; }
};

// Minimal IRobotIOStream that just captures what was written, so tests
// can inspect the telemetry Battery::is_ok sends out.
class CapturingIOStream : public IRobotIOStream {
public:
  uint8_t buffer[32] = {0};
  size_t bytes_written = 0;

  int available() override { return 0; }
  int read() override { return -1; }
  size_t write(uint8_t c) override {
    if (bytes_written < sizeof(buffer)) {
      buffer[bytes_written] = c;
    }
    bytes_written++;
    return 1;
  }
  size_t write(uint8_t *data, size_t size) override {
    for (size_t i = 0; i < size; i++) {
      write(data[i]);
    }
    return size;
  }
};

// Pass-through filter stand-in so the cutoff/hysteresis tests exercise
// Battery's state machine in isolation from filter math, which is covered
// separately below and in test_filter.cpp.
class IdentityFilter : public IFilter<float> {
public:
  float next(float input) override { return input; }
};

// Filter returning a configurable float value regardless of input, used to
// exercise rounding and [0, UINT16_MAX] clamping on the filter's output.
class FixedValueFilter : public IFilter<float> {
public:
  float output = 0.0f;
  float next(float) override { return output; }
};

uint16_t decode_reported_voltage_mVDC(const CapturingIOStream &io_stream) {
  // battery_voltage_mvdc is a little-endian uint16_t right after id (1
  // byte), tick (4 bytes) and version_ID (4 bytes) - see RobotPackets.h
  return static_cast<uint16_t>(io_stream.buffer[9]) |
         (static_cast<uint16_t>(io_stream.buffer[10]) << 8);
}

const uint16_t CUTOFF_mVDC = 450;
const uint16_t HYSTERESIS_mVDC = 50;
} // namespace

void setUp(void) {
  // set stuff up here
}

void tearDown(void) {
  // clean stuff up here
}

void test_battery_ok_above_cutoff(void) {
  StubBatterySensor sensor;
  sensor.voltage_mVDC = CUTOFF_mVDC + 1;
  StubCurrentSensor current_sensor;
  CapturingIOStream io_stream;
  RobotPrinter printer(io_stream);
  IdentityFilter filter;
  Battery battery(sensor, current_sensor, printer, filter, CUTOFF_mVDC,
                  HYSTERESIS_mVDC);

  TEST_ASSERT_TRUE(battery.is_ok(0));
}

void test_battery_dead_at_or_below_cutoff(void) {
  StubBatterySensor sensor;
  sensor.voltage_mVDC = CUTOFF_mVDC; // exactly at cutoff, not below
  StubCurrentSensor current_sensor;
  CapturingIOStream io_stream;
  RobotPrinter printer(io_stream);
  IdentityFilter filter;
  Battery battery(sensor, current_sensor, printer, filter, CUTOFF_mVDC,
                  HYSTERESIS_mVDC);

  TEST_ASSERT_FALSE(battery.is_ok(0));
}

void test_battery_stays_dead_until_hysteresis_cleared(void) {
  StubBatterySensor sensor;
  StubCurrentSensor current_sensor;
  CapturingIOStream io_stream;
  RobotPrinter printer(io_stream);
  IdentityFilter filter;
  Battery battery(sensor, current_sensor, printer, filter, CUTOFF_mVDC,
                  HYSTERESIS_mVDC);

  sensor.voltage_mVDC = CUTOFF_mVDC - 1;
  battery.is_ok(0); // drains below cutoff, enters dead state

  // Recovered above cutoff, but sitting exactly at (not past) the
  // hysteresis band - must not be considered ok yet.
  sensor.voltage_mVDC = CUTOFF_mVDC + HYSTERESIS_mVDC;
  TEST_ASSERT_FALSE(battery.is_ok(1000));
}

void test_battery_recovers_once_hysteresis_cleared(void) {
  StubBatterySensor sensor;
  StubCurrentSensor current_sensor;
  CapturingIOStream io_stream;
  RobotPrinter printer(io_stream);
  IdentityFilter filter;
  Battery battery(sensor, current_sensor, printer, filter, CUTOFF_mVDC,
                  HYSTERESIS_mVDC);

  sensor.voltage_mVDC = CUTOFF_mVDC - 1;
  battery.is_ok(0); // drains below cutoff, enters dead state

  sensor.voltage_mVDC = CUTOFF_mVDC + HYSTERESIS_mVDC + 1;
  TEST_ASSERT_TRUE(battery.is_ok(1000));
}

void test_battery_sends_status_packet_with_measured_voltage(void) {
  StubBatterySensor sensor;
  sensor.voltage_mVDC = 1234;
  StubCurrentSensor current_sensor;
  CapturingIOStream io_stream;
  RobotPrinter printer(io_stream);
  IdentityFilter filter;
  Battery battery(sensor, current_sensor, printer, filter, CUTOFF_mVDC,
                  HYSTERESIS_mVDC);

  battery.is_ok(2000);

  TEST_ASSERT_EQUAL(StatusPacket::SERIALIZED_SIZE, io_stream.bytes_written);
  TEST_ASSERT_EQUAL(1234, decode_reported_voltage_mVDC(io_stream));
}

void test_battery_sends_status_packet_with_measured_current(void) {
  StubBatterySensor sensor;
  StubCurrentSensor current_sensor;
  current_sensor.current_mA = 512;
  CapturingIOStream io_stream;
  RobotPrinter printer(io_stream);
  IdentityFilter filter;
  Battery battery(sensor, current_sensor, printer, filter, CUTOFF_mVDC,
                  HYSTERESIS_mVDC);

  battery.is_ok(2000);

  // total_current_mA and motor_current_mA are little-endian uint16_t
  // fields right after battery_voltage_mvdc - see RobotPackets.h
  uint16_t reported_total_current_mA =
      static_cast<uint16_t>(io_stream.buffer[11]) |
      (static_cast<uint16_t>(io_stream.buffer[12]) << 8);
  uint16_t reported_motor_current_mA =
      static_cast<uint16_t>(io_stream.buffer[13]) |
      (static_cast<uint16_t>(io_stream.buffer[14]) << 8);

  // total current comes from the sensor...
  TEST_ASSERT_EQUAL(512, reported_total_current_mA);
  // ...but there's no motor-specific sensor, so it must be flagged as not
  // measured rather than sent as a misleading 0.
  TEST_ASSERT_EQUAL(0xFFFF, reported_motor_current_mA);
}

void test_battery_single_low_spike_does_not_trip_cutoff(void) {
  StubBatterySensor sensor;
  StubCurrentSensor current_sensor;
  CapturingIOStream io_stream;
  RobotPrinter printer(io_stream);
  ExpFilter<float, 4> filter;
  Battery battery(sensor, current_sensor, printer, filter, CUTOFF_mVDC,
                  HYSTERESIS_mVDC);

  // Establish steady healthy reading above cutoff.
  sensor.voltage_mVDC = CUTOFF_mVDC + 40; // 490 mV
  TEST_ASSERT_TRUE(battery.is_ok(0));

  // Single noisy dip below cutoff: (3 * 490 + 410) / 4 = 470 mV > 450 mV,
  // so the low-battery cutoff must not trip and telemetry reports 470 mV.
  io_stream.bytes_written = 0;
  sensor.voltage_mVDC = CUTOFF_mVDC - 40; // 410 mV
  TEST_ASSERT_TRUE(battery.is_ok(1000));
  TEST_ASSERT_EQUAL(470, decode_reported_voltage_mVDC(io_stream));
}

void test_battery_sustained_low_voltage_trips_cutoff(void) {
  StubBatterySensor sensor;
  StubCurrentSensor current_sensor;
  CapturingIOStream io_stream;
  RobotPrinter printer(io_stream);
  ExpFilter<float, 4> filter;
  Battery battery(sensor, current_sensor, printer, filter, CUTOFF_mVDC,
                  HYSTERESIS_mVDC);

  sensor.voltage_mVDC = CUTOFF_mVDC + 40; // 490 mV
  TEST_ASSERT_TRUE(battery.is_ok(0));

  // Sustained reading at 410 mV:
  // step 1: 470.0 -> ok
  // step 2: 455.0 -> ok
  // step 3: 443.75 -> rounds to 444 <= 450 -> dead
  sensor.voltage_mVDC = CUTOFF_mVDC - 40; // 410 mV
  TEST_ASSERT_TRUE(battery.is_ok(1000));
  TEST_ASSERT_TRUE(battery.is_ok(2000));
  io_stream.bytes_written = 0;
  TEST_ASSERT_FALSE(battery.is_ok(3000));
  TEST_ASSERT_EQUAL(444, decode_reported_voltage_mVDC(io_stream));
}

void test_battery_filtered_recovery_ignores_single_spike_and_recovers(void) {
  StubBatterySensor sensor;
  StubCurrentSensor current_sensor;
  CapturingIOStream io_stream;
  RobotPrinter printer(io_stream);
  ExpFilter<float, 4> filter;
  Battery battery(sensor, current_sensor, printer, filter, CUTOFF_mVDC,
                  HYSTERESIS_mVDC);

  sensor.voltage_mVDC = CUTOFF_mVDC - 50; // 400 mV -> enters dead state
  TEST_ASSERT_FALSE(battery.is_ok(0));

  // Sustained reading at 600 mV (above 500 mV recovery threshold):
  // step 1: 450.0 <= 500 -> stays dead (single high spike ignored)
  // step 2: 487.5 -> 488 <= 500 -> stays dead
  // step 3: 515.625 -> 516 > 500 -> recovers
  sensor.voltage_mVDC = CUTOFF_mVDC + HYSTERESIS_mVDC + 100; // 600 mV
  TEST_ASSERT_FALSE(battery.is_ok(1000));
  TEST_ASSERT_FALSE(battery.is_ok(2000));
  io_stream.bytes_written = 0;
  TEST_ASSERT_TRUE(battery.is_ok(3000));
  TEST_ASSERT_EQUAL(516, decode_reported_voltage_mVDC(io_stream));
}

void test_battery_filters_high_pack_voltage_without_overflow(void) {
  StubBatterySensor sensor;
  sensor.voltage_mVDC = UINT16_MAX; // above 16-bit signed INT16_MAX on AVR
  StubCurrentSensor current_sensor;
  CapturingIOStream io_stream;
  RobotPrinter printer(io_stream);
  ExpFilter<float, 4> filter;
  Battery battery(sensor, current_sensor, printer, filter, CUTOFF_mVDC,
                  HYSTERESIS_mVDC);

  TEST_ASSERT_TRUE(battery.is_ok(0));
  TEST_ASSERT_EQUAL(UINT16_MAX, decode_reported_voltage_mVDC(io_stream));
}

void test_battery_rounds_and_clamps_filtered_voltage(void) {
  StubBatterySensor sensor;
  StubCurrentSensor current_sensor;
  CapturingIOStream io_stream;
  RobotPrinter printer(io_stream);
  FixedValueFilter filter;
  Battery battery(sensor, current_sensor, printer, filter, CUTOFF_mVDC,
                  HYSTERESIS_mVDC);

  filter.output = 1234.4f;
  TEST_ASSERT_TRUE(battery.is_ok(0));
  TEST_ASSERT_EQUAL(1234, decode_reported_voltage_mVDC(io_stream));

  io_stream.bytes_written = 0;
  filter.output = 1234.5f;
  TEST_ASSERT_TRUE(battery.is_ok(1000));
  TEST_ASSERT_EQUAL(1235, decode_reported_voltage_mVDC(io_stream));

  io_stream.bytes_written = 0;
  filter.output = 65534.6f;
  TEST_ASSERT_TRUE(battery.is_ok(2000));
  TEST_ASSERT_EQUAL(UINT16_MAX, decode_reported_voltage_mVDC(io_stream));

  io_stream.bytes_written = 0;
  filter.output = 70000.0f;
  TEST_ASSERT_TRUE(battery.is_ok(3000));
  TEST_ASSERT_EQUAL(UINT16_MAX, decode_reported_voltage_mVDC(io_stream));

  io_stream.bytes_written = 0;
  filter.output = -5.0f;
  TEST_ASSERT_FALSE(battery.is_ok(4000));
  TEST_ASSERT_EQUAL(0, decode_reported_voltage_mVDC(io_stream));
}

int main(int argc, char **argv) {
  UNITY_BEGIN();

  RUN_TEST(test_battery_ok_above_cutoff);
  RUN_TEST(test_battery_dead_at_or_below_cutoff);
  RUN_TEST(test_battery_stays_dead_until_hysteresis_cleared);
  RUN_TEST(test_battery_recovers_once_hysteresis_cleared);
  RUN_TEST(test_battery_sends_status_packet_with_measured_voltage);
  RUN_TEST(test_battery_sends_status_packet_with_measured_current);
  RUN_TEST(test_battery_single_low_spike_does_not_trip_cutoff);
  RUN_TEST(test_battery_sustained_low_voltage_trips_cutoff);
  RUN_TEST(test_battery_filtered_recovery_ignores_single_spike_and_recovers);
  RUN_TEST(test_battery_filters_high_pack_voltage_without_overflow);
  RUN_TEST(test_battery_rounds_and_clamps_filtered_voltage);

  UNITY_END();

  stop_simavr();

  return 0;
}
