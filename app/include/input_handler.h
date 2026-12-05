#ifndef INPUT_HANDLER_H
#define INPUT_HANDLER_H

// input handler - debounces the 4 buttons and turns presses into timer state changes.
// The four different states are defined as: STUDY, BREAK, PAUSE, RESET and ON/OFF

#define STUDY_MINUTES    1
#define BREAK_MINUTES    1
#define DEBOUNCE_MS     30   // a level must be steady this long to count 

void input_handler_update(void);
void input_handler_update_at(long long now_ms);

#endif
