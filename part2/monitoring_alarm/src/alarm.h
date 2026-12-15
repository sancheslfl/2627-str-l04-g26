#ifndef ALARM_EVENTS_H
#define ALARM_EVENTS_H

enum AlarmEvent {
    ALARM_CLOCK       = 1U,         // 0001
    ALARM_TEMPERATURE = 1U << 1     // 0010
};

#endif
