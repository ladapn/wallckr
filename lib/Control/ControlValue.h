#ifndef CONTROL_VALUE_H
#define CONTROL_VALUE_H

#include <math.h>

/**
 * Numeric type used by the steering control path (side distance regulator,
 * steering command filter, AutoSteering) and by the front sonar filter.
 * Changing it here switches all of them, and the tests that follow it, at
 * once. Supported types are int and float: those are the types that
 * round_to_int() and ExpFilterMath::compute() have overloads for.
 */
using ControlValue = float;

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
  return static_cast<int>(lroundf(value));
}

#endif // CONTROL_VALUE_H
