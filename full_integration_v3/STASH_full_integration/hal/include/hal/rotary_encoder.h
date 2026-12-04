// Header file for rotary encoder hardware

#ifndef STASH_ROTARY_ENCODER_H
#define STASH_ROTARY_ENCODER_H
#include <stdbool.h>
#include <stdint.h>

// Initialization
bool rotary_encoder_init(void);

// Rotation changing
int8_t rotary_encoder_get_delta(void);

// For push button
bool rotary_encoder_is_button_pressed(void);

// Cleanup
void rotary_encoder_cleanup(void);

#endif
