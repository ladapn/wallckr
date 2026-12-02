#include "../../common/simulated_uart.h"
#include "../../common/stop_simavr.h"
#include "BLEJoystickDecoder.h"
#include "ExternalCommandDecoder.h"
#include "MotionConstants.h"
#include "OvladackaParser.h"
#include "RobotCommand.h"
#include <unity.h>

void setUp(void) {
  // set stuff up here
}

void tearDown(void) {
  // clean stuff up here
}

void test_simulated_uart(void) {
  char in_data[] = "abcdEFGH";
  auto num_of_elements = sizeof(in_data) / sizeof(char);
  SimulatedUART sim_uart(in_data, num_of_elements);

  char out_data[num_of_elements];
  for (unsigned long i = 0; i < num_of_elements; i++) {
    out_data[i] = sim_uart.read();
  }

  TEST_ASSERT_EQUAL_CHAR_ARRAY(in_data, out_data, num_of_elements);
}

void test_check_external_command_speed_ovladacka(void) {
  OvladackaParser in_parser;
  char in_data[] = ":a!";
  SimulatedUART sim_uart(in_data, sizeof(in_data) / sizeof(char));
  ExternalCommandDecoder ext_comm_dec(sim_uart, in_parser);

  RobotCommand rob_cmd_actual;
  RobotCommand rob_cmd_expected;

  rob_cmd_expected.desired_speed = SPEED_INCREMENT;

  ext_comm_dec.check_external_command(rob_cmd_actual);

  // Compare fields individually rather than raw struct bytes: RobotCommand
  // has padding between its int fields and the trailing bool, and that
  // padding is uninitialized - a memcmp of two separately constructed
  // instances can spuriously differ even when every field matches.
  TEST_ASSERT_EQUAL(rob_cmd_expected.desired_speed,
                    rob_cmd_actual.desired_speed);
  TEST_ASSERT_EQUAL(rob_cmd_expected.desired_servo_angle,
                    rob_cmd_actual.desired_servo_angle);
  TEST_ASSERT_EQUAL(rob_cmd_expected.enable_automatic_operation,
                    rob_cmd_actual.enable_automatic_operation);
}

void test_check_external_command_angle_ovladacka(void) {
  OvladackaParser in_parser;
  char in_data[] = ":b!";
  SimulatedUART sim_uart(in_data, sizeof(in_data) / sizeof(char));
  ExternalCommandDecoder ext_comm_dec(sim_uart, in_parser);

  RobotCommand rob_cmd_actual;
  RobotCommand rob_cmd_expected;

  rob_cmd_expected.desired_servo_angle = SERVO_CENTER - SERVO_INCREMENT;

  ext_comm_dec.check_external_command(rob_cmd_actual);

  // Compare fields individually rather than raw struct bytes: RobotCommand
  // has padding between its int fields and the trailing bool, and that
  // padding is uninitialized - a memcmp of two separately constructed
  // instances can spuriously differ even when every field matches.
  TEST_ASSERT_EQUAL(rob_cmd_expected.desired_speed,
                    rob_cmd_actual.desired_speed);
  TEST_ASSERT_EQUAL(rob_cmd_expected.desired_servo_angle,
                    rob_cmd_actual.desired_servo_angle);
  TEST_ASSERT_EQUAL(rob_cmd_expected.enable_automatic_operation,
                    rob_cmd_actual.enable_automatic_operation);
}

// Several commands read in one go (as happens when bytes pile up in the
// serial buffer while the loop pings the sensors) each take effect.
void test_check_external_command_burst_ovladacka(void) {
  OvladackaParser in_parser;
  char in_data[] = ":a!:a!:b!";
  // Without the trailing '\0', which is not part of the stream.
  SimulatedUART sim_uart(in_data, sizeof(in_data) - 1);
  ExternalCommandDecoder ext_comm_dec(sim_uart, in_parser);

  RobotCommand rob_cmd_actual;
  RobotCommand rob_cmd_expected;

  rob_cmd_expected.desired_speed = 2 * SPEED_INCREMENT;
  rob_cmd_expected.desired_servo_angle = SERVO_CENTER - SERVO_INCREMENT;

  // One call per loop pass, as PollingRobotRunner does, until the stream is
  // empty.
  int calls = 0;
  while (sim_uart.available() > 0 && calls < 3) {
    ext_comm_dec.check_external_command(rob_cmd_actual);
    calls++;
  }

  TEST_ASSERT_EQUAL(0, sim_uart.available());
  TEST_ASSERT_EQUAL(rob_cmd_expected.desired_speed,
                    rob_cmd_actual.desired_speed);
  TEST_ASSERT_EQUAL(rob_cmd_expected.desired_servo_angle,
                    rob_cmd_actual.desired_servo_angle);
  TEST_ASSERT_EQUAL(rob_cmd_expected.enable_automatic_operation,
                    rob_cmd_actual.enable_automatic_operation);
}

void test_check_external_command_speed_BLE_joy(void) {
  BLEJoystickDecoder in_parser;
  char in_data[] = {'A', 'a',
                    '\0'}; // Command to increase speed in BLE Joystick format
  SimulatedUART sim_uart(in_data, sizeof(in_data) / sizeof(char));
  ExternalCommandDecoder ext_comm_dec(sim_uart, in_parser);

  RobotCommand rob_cmd_actual;
  RobotCommand rob_cmd_expected;

  rob_cmd_expected.desired_speed = 50;

  ext_comm_dec.check_external_command(rob_cmd_actual);

  // Compare fields individually rather than raw struct bytes: RobotCommand
  // has padding between its int fields and the trailing bool, and that
  // padding is uninitialized - a memcmp of two separately constructed
  // instances can spuriously differ even when every field matches.
  TEST_ASSERT_EQUAL(rob_cmd_expected.desired_speed,
                    rob_cmd_actual.desired_speed);
  TEST_ASSERT_EQUAL(rob_cmd_expected.desired_servo_angle,
                    rob_cmd_actual.desired_servo_angle);
  TEST_ASSERT_EQUAL(rob_cmd_expected.enable_automatic_operation,
                    rob_cmd_actual.enable_automatic_operation);
}

void test_check_external_command_angle_BLE_joy(void) {
  BLEJoystickDecoder in_parser;
  char in_data[] = {
      'B', 'b', '\0'}; // Command to decrease servo angle in BLE Joystick format
  SimulatedUART sim_uart(in_data, sizeof(in_data) / sizeof(char));
  ExternalCommandDecoder ext_comm_dec(sim_uart, in_parser);

  RobotCommand rob_cmd_actual;
  RobotCommand rob_cmd_expected;

  rob_cmd_expected.desired_servo_angle = 70;

  ext_comm_dec.check_external_command(rob_cmd_actual);

  // Compare fields individually rather than raw struct bytes: RobotCommand
  // has padding between its int fields and the trailing bool, and that
  // padding is uninitialized - a memcmp of two separately constructed
  // instances can spuriously differ even when every field matches.
  TEST_ASSERT_EQUAL(rob_cmd_expected.desired_speed,
                    rob_cmd_actual.desired_speed);
  TEST_ASSERT_EQUAL(rob_cmd_expected.desired_servo_angle,
                    rob_cmd_actual.desired_servo_angle);
  TEST_ASSERT_EQUAL(rob_cmd_expected.enable_automatic_operation,
                    rob_cmd_actual.enable_automatic_operation);
}

int main(int argc, char **argv) {
  UNITY_BEGIN();

  RUN_TEST(test_simulated_uart);
  RUN_TEST(test_check_external_command_speed_ovladacka);
  RUN_TEST(test_check_external_command_angle_ovladacka);
  RUN_TEST(test_check_external_command_burst_ovladacka);

  RUN_TEST(test_check_external_command_speed_BLE_joy);
  RUN_TEST(test_check_external_command_angle_BLE_joy);

  UNITY_END();

  stop_simavr();

  return 0;
}
