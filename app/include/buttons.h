#ifndef BUTTONS_H
#define BUTTONS_H
#include <stdbool.h>

// This module reads the different states the buttons is in to update the entire system

typedef enum {
    BTN_NONE = 0,
    BTN_STUDY,
    BTN_BREAK,
    BTN_PAUSE,
    BTN_IDLE,
    BTN_POWER
} Button;

// Struct used to decide which button is got pressed and is active 
typedef struct {
    Button group;
    bool power;
} ButtonSample;

int buttons_read(ButtonSample *sample);
#endif
