// Header file for connecting the motion sensor and buzzer, and audio and rotary encoder

#ifndef STASH_EXTRAS_H
#define STASH_EXTRAS_H
void Extras_init(void);
void Extras_update(void);
void Extras_cleanup(void);

int Extras_motion_status(void);
int Extras_music_volume(void);

#endif
