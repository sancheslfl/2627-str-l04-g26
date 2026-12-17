#ifndef ALARM_EVT_H
#define ALARM_EVT_H

// Events sent by the RTC and temperature tasks to the sound queue.
typedef enum {
    ALARM_EVT_TEMP = 1,
    ALARM_EVT_CLOCK = 2,
    SOUND_EVT_CONFIG_CHANGED = 3
} AlarmEvt;

#endif
