#ifndef SOUND_EVT_H
#define SOUND_EVT_H

// Events sent to the sound queue.
typedef enum {
    SOUND_EVT_TEMP_ALARM = 1,
    SOUND_EVT_CLOCK_ALARM = 2,
    SOUND_EVT_CONFIG_CHANGED = 3
} SoundEvt;

#endif
