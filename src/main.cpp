#include "ArduinoBatterySensor.h"
#include "ArduinoBoardConfig.h"
#include "ArduinoCurrentSensor.h"
#include "ArduinoMotorController.h"
#include "ArduinoRobotIndicators.h"
#include "ArduinoSerialStream.h"
#include "ArduinoSteeringServo.h"
#include "ArduinoUltraSoundSensor.h"
#include "Battery.h"
#include "ControlValue.h"
#include "ExpFilter.h"
#include "PollingRobotRunner.h"
#include "Robot.h"
#include "RobotPrinter.h"
#include <Arduino.h>

// cppcheck-suppress unusedFunction ; called by the Arduino core's own main()
void setup() {
  // Initialize serial communication representing wired UART over USB connection
  Serial.begin(115200);
  Serial.println("wallckr");

  // Initialize serial communication representing wireless Bluetooth Low Energy
  // (BLE) connection BLE module is connected to Serial3
  Serial3.begin(115200); // 9600 default

  // Issue AT command to set BLE module name to "wallckr"
  Serial3.write("AT NAMEwallckr\r\n");
}

// cppcheck-suppress unusedFunction ; called by the Arduino core's own main()
void loop() {

  ArduinoSerialStream arduino_serial_stream(Serial3);
  RobotPrinter BLE_out(arduino_serial_stream);
  ArduinoUltraSoundSensor sonar_front(TRIGGER_PIN_FRONT, ECHO_PIN_FRONT,
                                      MAX_DISTANCE_CM);
  ArduinoUltraSoundSensor sonar_right_front(
      TRIGGER_PIN_RIGHT_FRONT, ECHO_PIN_RIGHT_FRONT, MAX_DISTANCE_CM);
  ArduinoUltraSoundSensor sonar_right_center(
      TRIGGER_PIN_RIGHT_CENTER, ECHO_PIN_RIGHT_CENTER, MAX_DISTANCE_CM);
  DistanceSensors distance_sensors = {sonar_front, sonar_right_front,
                                      sonar_right_center};
  Sensing robot_sensing(distance_sensors, BLE_out);

  const uint8_t BATTERY_VOLTAGE_DIVIDER_FACTOR = 16;
  ArduinoBatterySensor battery_sensor(BATTERY_VOLTAGE_DIVIDER_FACTOR);
  ArduinoCurrentSensor current_sensor;
  const int BATTERY_CELL_COUNT = 8;
  const uint16_t BATTERY_CELL_CUTOFF_mVDC = 900;
  const uint16_t BATTERY_PACK_CUTOFF_mVDC =
      BATTERY_CELL_CUTOFF_mVDC * BATTERY_CELL_COUNT;
  const uint16_t BATTERY_HYSTERESIS_mVDC = 800;
  // Status checks run every 1 s (see TimeManager), so N = 4 gives a ~3.5 s
  // time constant: smooths out single-sample ADC glitches while still catching
  // sustained low voltage within a few seconds.
  constexpr int BATTERY_FILTER_N = 4;
  ExpFilter<float, BATTERY_FILTER_N> battery_voltage_filter;
  Battery robot_battery(battery_sensor, current_sensor, BLE_out,
                        battery_voltage_filter, BATTERY_PACK_CUTOFF_mVDC,
                        BATTERY_HYSTERESIS_mVDC);

  ArduinoMotorController motor_controller(MOTOR_DIRECTION_PIN, MOTOR_PWM_PIN,
                                          MOTOR_BRAKE_PIN);
  ArduinoSteeringServo steering_servo(SERVO_PWM_PIN);
  Motion robot_motion(motor_controller, steering_servo);

  OvladackaParser ovladacka_parser;
  ExternalCommandDecoder external_command_decoder(arduino_serial_stream,
                                                  ovladacka_parser);

  constexpr int FILTER_N = 4;
  ExpFilter<ControlValue, FILTER_N> servo_cmd_filter;

  const ControlValue K_GAIN = 5.0f;
  const int RIGHT_DISTANCE_SETPOINT_CM = 25;
  const int INSENSITIV_CM = 2;
  const int REGULATOR_ACTION_LIMIT_UP = 45;
  const int REGULATOR_ACTION_LIMIT_BOTTOM = -30;
  Regulator_P<ControlValue> side_distance_regulator(
      K_GAIN, RIGHT_DISTANCE_SETPOINT_CM, INSENSITIV_CM,
      REGULATOR_ACTION_LIMIT_UP, REGULATOR_ACTION_LIMIT_BOTTOM);
  ArduinoRobotIndicators robot_indicators;
  AutoSteering<ControlValue> wall_following_steering(
      RIGHT_DISTANCE_SETPOINT_CM, side_distance_regulator, servo_cmd_filter);

  Robot robot(robot_sensing, robot_battery, robot_motion,
              wall_following_steering, external_command_decoder,
              robot_indicators);

  PollingRobotRunner robot_runner(robot);

  while (true) {
    robot_runner.run_once(millis());
  }
}
