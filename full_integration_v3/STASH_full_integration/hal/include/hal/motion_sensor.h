// Header file for motion detector hardware

#ifndef MOTION_SENSOR_H
#define MOTION_SENSOR_H
#include <stdbool.h>

// Initialization
int MotionSensor_init(void);

// Motion detection
bool MotionSensor_detected(void);

// Cleanup
void MotionSensor_cleanup(void);
#endif
