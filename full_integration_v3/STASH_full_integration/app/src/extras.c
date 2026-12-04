// This file connects the motion sensor and buzzer, and audio and rotary encoder

#define _POSIX_C_SOURCE 200809L

#include "extras.h"
#include "hal/motion_sensor.h"
#include "hal/buzzer_gpio.h"
#include "hal/rotary_encoder.h"
#include "hal/audio.h"
#include "timer.h"

#include <stdbool.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <time.h>

#ifndef STASH_ENABLE_ROTARY_ENCODER
#define STASH_ENABLE_ROTARY_ENCODER 0
#endif

#define DEFAULT_WAV_FILE "/mnt/remote/home/debian/music/study_music.wav"
#define MOTION_CHECK_INTERVAL_MS 100
#define LEAVE_DELAY_MS 30000
#define BUTTON_DEBOUNCE_MS 250
#define VOLUME_STEP 0.05f

static bool motion_ready, encoder_ready, audio_ready;
static int last_motion_status = -1;
static int64_t last_motion_ms, last_motion_check_ms;
static bool alarm_triggered;
static bool was_studying;

static float volume = 0.50f;
static bool audio_paused, previous_button;
static int64_t last_button_press_ms;

static int64_t now_ms(void)
{
    struct timespec t;
    clock_gettime(CLOCK_MONOTONIC, &t);
    return (int64_t)t.tv_sec * 1000 + t.tv_nsec / 1000000;
}

// Initialization
void Extras_init(void)
{
    int64_t now = now_ms();

    last_motion_ms = now;
    last_motion_status = -1;
    last_motion_check_ms = now - MOTION_CHECK_INTERVAL_MS;
    last_button_press_ms = now - BUTTON_DEBOUNCE_MS;
    alarm_triggered = false;
    was_studying = false;

    // Setting up motion sensor
    motion_ready = MotionSensor_init() == 0;

    if (!motion_ready)
        fputs("Warning: motion sensor unavailable. Timer still works\n", stderr);

// Setting up encoder
#if STASH_ENABLE_ROTARY_ENCODER
    encoder_ready = rotary_encoder_init();

    if (!encoder_ready)
        fputs("Warning: music encoder unavailable\n", stderr);
#else
    puts("Rotary controls disabled");
#endif

    // Setting up music
    const char *wav = getenv("STASH_WAV_FILE");

    if (!wav || !wav[0])
        wav = DEFAULT_WAV_FILE;

    audio_ready = audio_init(wav);

    if (audio_ready) {
        audio_set_volume(volume);

        if (!audio_play()) {
            audio_cleanup();
            audio_ready = false;
        }
    }

    if (!audio_ready)
        fputs("Warning: music unavailable. Timer still works\n", stderr);
}

// Updating alerts and controls
void Extras_update(void)
{
    int64_t now = now_ms();

    int hours = 0;
    int minutes = 0;
    int seconds = 0;

    // Study state timer inactivity timer reset
    TimerState state = get_state(&hours, &minutes, &seconds);
    bool studying = (state == TIMER_STUDY);

    // Restart inactivity timing when entering or leaving Study
    if (studying != was_studying) {
        last_motion_ms = now;
        alarm_triggered = false;
    }

    was_studying = studying;

    if (!studying) {
        last_motion_ms = now;
        alarm_triggered = false;
    }

    // Motion sensor polling and buzzer alert
    if (motion_ready && now - last_motion_check_ms >= MOTION_CHECK_INTERVAL_MS) {

        last_motion_check_ms = now;
        last_motion_status = MotionSensor_detected() ? 1 : 0;

        // Only sound the inactivity alert during Study state
        if (studying) {
            if (last_motion_status) {
                last_motion_ms = now;
                alarm_triggered = false;
            } 
            else if (!alarm_triggered && now - last_motion_ms >= LEAVE_DELAY_MS) {

                alarm_triggered = true;
                puts("No motion for 30 seconds during Study. Sounding alert.");
                Buzzer_motion_alert_start();
            }
        }
    }

    Buzzer_update();

    // Rotary encoder volume control and pausing
    if (!encoder_ready)
        return;

    int8_t delta = rotary_encoder_get_delta();

    if (delta && audio_ready) {
        volume += (float)delta * VOLUME_STEP;

        if (volume > 1.0f)
            volume = 1.0f;

        if (volume < 0.0f)
            volume = 0.0f;

        audio_set_volume(volume);
        printf("Volume: %.0f%%\n", volume * 100.0f);
    }

    bool pressed = rotary_encoder_is_button_pressed();

    if (audio_ready && pressed && !previous_button &&
        now - last_button_press_ms >= BUTTON_DEBOUNCE_MS) {

        last_button_press_ms = now;

        if (audio_paused)
            audio_resume();
        else
            audio_pause();

        audio_paused = !audio_paused;

        puts(audio_paused ? "Music paused" : "Music resumed");
    }

    previous_button = pressed;
}

// Cleanup
void Extras_cleanup(void)
{
    if (audio_ready)
        audio_cleanup();

    audio_ready = false;

    if (encoder_ready)
        rotary_encoder_cleanup();

    encoder_ready = false;

    if (motion_ready)
        MotionSensor_cleanup();

    motion_ready = false;
}

// Motion sensor status
int Extras_motion_status(void)
{
    return motion_ready ? last_motion_status : -1;
}

// Return music volume
int Extras_music_volume(void)
{
    if (!audio_ready)
        return -1;

    return (int)(volume * 100.0f + 0.5f);
}

