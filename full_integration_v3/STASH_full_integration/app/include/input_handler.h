#ifndef INPUT_HANDLER_H
#define INPUT_HANDLER_H

//input_handler.h - debounces the 4 buttons and turns presses into timer state changes.
// The different state changes are: STUDY, BREAK, PAUSE, RESET and ON/OFF

#define DEBOUNCE_MS     30   // a level must be steady this long to count 

void input_handler_set_durations(int study_minutes, int break_minutes);
void input_handler_update(void);
void input_handler_update_at(long long now_ms);

#endif
