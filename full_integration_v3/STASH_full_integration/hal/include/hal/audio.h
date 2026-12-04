// Header file for audio

#ifndef STASH_AUDIO_H
#define STASH_AUDIO_H
#include <stdbool.h>

// Initialize
bool audio_init(const char *wav_path);
bool audio_play(void);

// Pause audio
void audio_pause(void);

// Resume audio
void audio_resume(void);

// Set volume for audio
void audio_set_volume(float volume);

// Cleanup
void audio_cleanup(void);
#endif
