// Header file for connecting the motion sensor and buzzer, and audio and rotary encoder

#ifndef STASH_EXTRAS_H
#define STASH_EXTRAS_H

// Initialization
void Extras_init(void);

// Updating alerts and controls
void Extras_update(void);

// Cleanup
void Extras_cleanup(void);

// Motion sensor status
int Extras_motion_status(void);

// Volume control
int Extras_music_volume(void);

#endif
