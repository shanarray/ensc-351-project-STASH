#ifndef LED_H
#define LED_H

#include <stdbool.h>

// This module is used to control the LED lights, to make it correspond to the different states of the timer

typedef enum {
    LED_RED = 0,
    LED_YELLOW,
    LED_GREEN
} LedColor;

void Led_init(void);
void Led_cleanup(void);
void Led_setState(LedColor color, bool state);
bool Led_getState(LedColor color);

#endif
