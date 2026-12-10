#include "rtc_service.h"
#include "mbed.h"
#include <time.h>

// ========================================
// RTC initialization
// ========================================
extern uint8_t ALAC;
static AlarmConfig current_alarm = {12, 0, 0};

static struct tm to_tm(DateTime *dateTime);
static int validate_date_time(const DateTime *dateTime);

// ========================================
// Date and time operations
// ========================================

/*
    Fail codes:
        1 - Invalid date
        2 - Invalid time
        3 - Conversion failure 
*/
int clock_set_date_time(DateTime *dateTime) 
{
    int result = validate_date_time(dateTime);

    if (result != 0) return result;

    struct tm dt = to_tm(dateTime);
    time_t dt_parsed = mktime(&dt);

    if (dt_parsed == (time_t)-1) return 3; // if mktime fails, return 3 for conversion error

    set_time(dt_parsed);
    return 0;
}

DateTime clock_get_date_time(void)
{
    time_t now = time(NULL);
    struct tm *t = localtime(&now);

    struct DateTime dt = {};

    dt.year = t->tm_year + 1900;
    dt.month = t->tm_mon + 1;
    dt.day = t->tm_mday;
    dt.hours = t->tm_hour;
    dt.minutes = t->tm_min;
    dt.seconds = t->tm_sec;

    return dt;
}


static struct tm to_tm(DateTime *dateTime) 
{
    struct tm t = {};

    t.tm_year = dateTime->year - 1900;
    t.tm_mon = dateTime->month - 1;
    t.tm_mday = dateTime->day;
    t.tm_hour = dateTime->hours;
    t.tm_min = dateTime->minutes;
    t.tm_sec = dateTime->seconds;
    t.tm_isdst = 0;

    return t;
}

static bool is_valid_time(int hours, int minutes, int seconds) 
{
    if (hours < 0 || hours > 23)
        return false;

    if (minutes < 0 || minutes > 59)
        return false;

    if (seconds < 0 || seconds > 59)
        return false;

    return true;
}

static int validate_date_time(const DateTime *dateTime) 
{
    const int days_in_month[12] = {
        31, 28, 31, 30, 31, 30,
        31, 31, 30, 31, 30, 31
    };

    if (dateTime->year < 1970 || dateTime->year > 2037)
        return 1;

    if (dateTime->month < 1 || dateTime->month > 12)
        return 1;

    int max_days = days_in_month[dateTime->month - 1];

    if (dateTime->month == 2 && dateTime->year % 4 == 0)
        max_days = 29;

    if (dateTime->day < 1 || dateTime->day > max_days)
        return 1;

    if (!is_valid_time(dateTime->hours, dateTime->minutes, dateTime->seconds))
        return 2;

    return 0;
}

// ========================================
// Alarm clock configuration
// ========================================

AlarmConfig clock_get_alarm(void) 
{
    return current_alarm;
}

int clock_set_alarm(const AlarmConfig *config) 
{
    int result = is_valid_time(config->hours, config->minutes, config->seconds);
    if (!result) return 1;
    

    current_alarm = *config;

    return 0;
}

void clock_set_alarm_enabled(bool enabled)
{
    ALAC = enabled;
}

// ========================================
// Alarm clock detection
// ========================================

// TODO
