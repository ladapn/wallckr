#ifndef CONTROL_VALUE_H
#define CONTROL_VALUE_H

#include "Fixed16.h"

/**
 * Numeric type used by the steering control path: side distance regulator,
 * steering command filter, AutoSteering and the sonar filter. Changing it here
 * switches the whole chain (and the tests that follow it) at once.
 */
using ControlValue = Fixed16;

// round_to_int(Fixed16) is defined in Fixed16.h

/**
 * Round a control value to the nearest integer, halves away from zero. Used
 * where a control value leaves the control path, e.g. as a whole servo degree
 * or a whole cm, so that the conversion does not silently truncate.
 * @param[in] value value to round
 * @return nearest integer
 */
inline int round_to_int(int value) { return value; }

/**
 * @copydoc round_to_int(int)
 */
inline int round_to_int(float value) {
  return static_cast<int>(value < 0 ? value - 0.5f : value + 0.5f);
}

#endif // CONTROL_VALUE_H
