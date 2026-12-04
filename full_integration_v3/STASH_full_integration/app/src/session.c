#define _POSIX_C_SOURCE 200809L

#include "session.h"
#include "keypad.h"
#include "feedback_system.h"
#include "input_handler.h"
#include "hal/lcd.h"
#include "timer.h"
#include "web_status.h"

#include <stdio.h>
#include <string.h>
#include <time.h>
#include <stdint.h>

#define BUTTON_LINE 33

// Pauses program execution for the specified number of milliseconds.
static void delay_ms(long ms)
{
    struct timespec t = {
        ms / 1000,
        (ms % 1000) * 1000000L
    };
    nanosleep(&t, NULL);
}

// Returns the current monotonic time in milliseconds.
// Used to accurately track elapsed study and break time.
static int64_t session_time_ms(void)
{
    struct timespec t;
    clock_gettime(CLOCK_MONOTONIC, &t);

    return (int64_t)t.tv_sec * 1000 +
           t.tv_nsec / 1000000;
}

// Checks whether the rotary encoder switch button is pressed.
static bool sw_pressed(struct gpiod_line_request *button)
{
    return gpiod_line_request_get_value(
        button, BUTTON_LINE) == GPIOD_LINE_VALUE_INACTIVE;
}

// Displays the selected study and break durations on the LCD.
void display_confirmation(int study, int rest)
{
    char line[17];

    LCD_clear();
    LCD_setCursor(0, 0);
    snprintf(line, sizeof(line), "Study: %d min", study);
    LCD_printString(line);

    LCD_setCursor(1, 0);
    snprintf(line, sizeof(line), "Break: %d min", rest);
    LCD_printString(line);
}

// Waits for the user to confirm or cancel the selected session.
// The rotary switch starts the session, while '*' returns to the previous screen.
bool confirm_session(struct gpiod_line_request *button,
                     int study, int rest,
                     volatile sig_atomic_t *running)
{
    display_confirmation(study, rest);
    delay_ms(1000);

    LCD_clear();
    LCD_setCursor(0, 0);
    LCD_printString("Press SW to start");
    LCD_setCursor(1, 0);
    LCD_printString("*=Back");

    while (*running) {
        input_handler_update();
        FeedbackSystem_update();

        if (sw_pressed(button)) {
            delay_ms(30);
            if (sw_pressed(button)) {
                while (*running && sw_pressed(button)) {
                    input_handler_update();
                    FeedbackSystem_update();
                    delay_ms(10);
                }
                return *running;
            }
        }

        if (keypad_scan() == '*') {
            delay_ms(30);
            if (keypad_scan() == '*') {
                while (*running && keypad_scan() != '\0')
                    delay_ms(10);
                return false;
            }
        }

        delay_ms(10);
    }

    return false;
}

// Runs the active study and break session.
// Tracks actual time spent studying and on breaks, including pauses and manual switches.
bool run_session_active(int study_minutes, int break_minutes,
                        bool is_pomodoro,
                        volatile sig_atomic_t *running)
{
    // Tracks the number of completed study periods.
    int completed_studies = 0;
    int initial_h = 0, initial_m = 0, initial_s = 0;

    TimerState active_phase =
        get_state(&initial_h, &initial_m, &initial_s);

    TimerState last_state = TIMER_OFF;
    int last_seconds = -1;

    // Accumulate actual running time across all phases.
    int64_t study_ms = 0;
    int64_t break_ms = 0;
    int64_t last_tick = session_time_ms();

    TimerState counted_state = active_phase;

    while (*running) {
        // Measure the state that was running before inputs.
        int64_t now = session_time_ms();
        int64_t elapsed = now - last_tick;

        if (elapsed < 0)
            elapsed = 0;

        if (counted_state == TIMER_STUDY)
            study_ms += elapsed;
        else if (counted_state == TIMER_BREAK)
            break_ms += elapsed;

        last_tick = now;

        // Existing hardware and timer updates.
        input_handler_update();
        FeedbackSystem_update();

        int h = 0, m = 0, sec = 0;
        TimerState state = get_state(&h, &m, &sec);

        // Reset/End: finish and save totals.
        if (state == TIMER_RESET || state == TIMER_OFF)
            break;

        // Automatic cycling
        if (state == TIMER_IDLE) {
            if (active_phase == TIMER_STUDY) {
                completed_studies++;

                int rest =
                    (is_pomodoro && completed_studies % 4 == 0)
                        ? 15 : break_minutes;

                timer_break(rest, 0);
                active_phase = TIMER_BREAK;

            } else if (active_phase == TIMER_BREAK) {
                timer_study(0, study_minutes, 0);
                active_phase = TIMER_STUDY;

            } else {
                break;
            }

            last_state = TIMER_OFF;
            last_seconds = -1;
            counted_state = active_phase;
            continue;
        }

        // Early Study/Break switches are counted correctly:
        // Study time stops when Break starts, and vice versa.
        if (state == TIMER_STUDY || state == TIMER_BREAK) {
            if (state != active_phase) {
                active_phase = state;
                last_state = TIMER_OFF;
                last_seconds = -1;
            }
        }

        // PAUSED is not included in either total.
        counted_state = state;

        // LCD display behavior
        int remaining = h * 3600 + m * 60 + sec;

        if (state != last_state || remaining != last_seconds) {
            char line[17];
            const char *label = "STUDY TIME";

            if (state == TIMER_PAUSED) {
                label = "PAUSED";
            } else if (active_phase == TIMER_BREAK) {
                label =
                    is_pomodoro && completed_studies > 0 &&
                    completed_studies % 4 == 0
                        ? "LONG BREAK" : "BREAK TIME";
            }

            LCD_clear();
            LCD_setCursor(0, 0);
            LCD_printString(label);
            LCD_setCursor(1, 0);

            snprintf(line, sizeof(line),
                     "%02d:%02d:%02d", h, m, sec);
            LCD_printString(line);

            last_state = state;
            last_seconds = remaining;
        }

        delay_ms(10);
    }

    // Save any final elapsed time since the last timer sample.
    int64_t now = session_time_ms();
    int64_t elapsed = now - last_tick;

    if (elapsed > 0) {
        if (counted_state == TIMER_STUDY)
            study_ms += elapsed;
        else if (counted_state == TIMER_BREAK)
            break_ms += elapsed;
    }

    int total_study = (int)((study_ms + 500) / 1000);
    int total_break = (int)((break_ms + 500) / 1000);

    // One combined summary for this station session.
    WebStatus_log_summary(total_study, total_break);

    return false;
}


// Validates the selected session durations, starts the study timer,
// and transfers control to the active session handler.
bool run_session(int study_minutes, int break_minutes,
                 bool is_pomodoro,
                 volatile sig_atomic_t *running)
{
    if (study_minutes < 1 || break_minutes < 1)
        return false;

    timer_study(0, study_minutes, 0);

    return run_session_active(
        study_minutes, break_minutes, is_pomodoro, running);
}


