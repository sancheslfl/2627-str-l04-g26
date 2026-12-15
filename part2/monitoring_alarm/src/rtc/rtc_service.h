
#ifndef RTC_SERVICE_H
#define RTC_SERVICE_H

#include "FreeRTOS.h"
#include "task.h"
#include "queue.h"
#include <time.h>

struct DateTime {
    int year;
    int month;
    int day;

    int hours;
    int minutes;
    int seconds;
};

struct AlarmConfig {
    int hours;
    int minutes;
    int seconds;
};

enum ClockResult {
    CLOCK_SUCCESS = 0,
    CLOCK_INVALID_DATE = 1,
    CLOCK_INVALID_TIME = 2,
    CLOCK_CONVERSION_ERROR = 3
};

// Initialize once before starting the scheduler. A NULL queue disables sound delivery.
bool clock_init(QueueHandle_t sound_queue);
time_t clock_get_timestamp(void);
DateTime clock_get_date_time(void);
int clock_set_date_time(const DateTime *dateTime);
AlarmConfig clock_get_alarm(void);
int clock_set_alarm(const AlarmConfig *config);

bool clock_is_alarm_enabled(void);
void clock_set_alarm_enabled(bool enabled);

#endif
