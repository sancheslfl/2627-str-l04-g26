
#include "rtc_service.h"
#include "alarm_evt.h"
#include "mbed.h"
#include "semphr.h"

#include <time.h>

<<<<<<< HEAD
// ========================================
// RTC initialization
// ========================================
extern uint8_t alac;
=======
extern uint8_t ALAC;

>>>>>>> e7652eb7d2ecd509c27e11c925e7f86ba0c1c78e
static AlarmConfig current_alarm = {12, 0, 0};

static SemaphoreHandle_t rtc_mutex;
static QueueHandle_t sound_queue;

static const uint32_t RTC_ALARM_FLAG = 0x02;
static const uint32_t RTC_ALARM_DISABLED = 0xFF;
static const uint32_t RTC_ALARM_TIME_ONLY = 0xF8;


static bool is_valid_date(int year, int month, int day)
{
    static const int days_in_month[] = {
        31, 28, 31, 30, 31, 30,
        31, 31, 30, 31, 30, 31
    };

    if (year < 1970 || year > 2037)         // limit of specification
        return false;

    if (month < 1 || month > 12)
        return false;

    int max_days = days_in_month[month - 1];

    if (month == 2 && year % 4 == 0)        // leap years (anos bissextos)
        max_days = 29;

    return day >= 1 && day <= max_days;
}

static bool is_valid_time(int hours, int minutes, int seconds)
{
    return hours >= 0 && hours <= 23 &&
           minutes >= 0 && minutes <= 59 &&
           seconds >= 0 && seconds <= 59;
}

static int validate_date_time(const DateTime *dateTime)
{
    if (!is_valid_date(dateTime->year, dateTime->month, dateTime->day))
        return CLOCK_INVALID_DATE;

    if (!is_valid_time(dateTime->hours, dateTime->minutes, dateTime->seconds))
        return CLOCK_INVALID_TIME;

    return CLOCK_SUCCESS;
}

static struct tm to_tm(const DateTime *dateTime)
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


static void rtc_alarm_isr(void)
{
    if (!(LPC_RTC->ILR & RTC_ALARM_FLAG))
        return;

    LPC_RTC->ILR = RTC_ALARM_FLAG;

    if (sound_queue == NULL)
        return;

    AlarmEvt event = ALARM_EVT_CLOCK;
    BaseType_t higher_priority_task_woken = pdFALSE;

    xQueueSendFromISR(sound_queue, &event, &higher_priority_task_woken);
    portYIELD_FROM_ISR(higher_priority_task_woken);
}

static void disarm_alarm(void)
{
    NVIC_DisableIRQ(RTC_IRQn);

    LPC_RTC->AMR = RTC_ALARM_DISABLED;
    LPC_RTC->ILR = RTC_ALARM_FLAG;

    NVIC_ClearPendingIRQ(RTC_IRQn);
}

static void arm_alarm(void)
{
    LPC_RTC->ALHOUR = current_alarm.hours;
    LPC_RTC->ALMIN = current_alarm.minutes;
    LPC_RTC->ALSEC = current_alarm.seconds;

    LPC_RTC->AMR = RTC_ALARM_TIME_ONLY;

    NVIC_EnableIRQ(RTC_IRQn);
}

bool clock_init(QueueHandle_t queue)
{
    rtc_mutex = xSemaphoreCreateMutex();

    if (rtc_mutex == NULL)
        return false;

    sound_queue = queue;

    NVIC_DisableIRQ(RTC_IRQn);

    // make sure the RTC is initialized
    time(NULL);

    LPC_RTC->CIIR = 0;
    LPC_RTC->ILR = 0x03;

    disarm_alarm();

    NVIC_SetVector(RTC_IRQn, (uintptr_t)&rtc_alarm_isr);

    NVIC_SetPriority(RTC_IRQn, (1U << __NVIC_PRIO_BITS) - 1U);

    return true;
}

int clock_set_date_time(const DateTime *dateTime)
{
    if (!dateTime)
        return CLOCK_INVALID_DATE;

    int result = validate_date_time(dateTime);

    if (result != CLOCK_SUCCESS)
        return result;

    struct tm t = to_tm(dateTime);

    xSemaphoreTake(rtc_mutex, portMAX_DELAY);

    time_t timestamp = mktime(&t);

    if (timestamp == (time_t)-1) {
        xSemaphoreGive(rtc_mutex);
        return CLOCK_CONVERSION_ERROR;  // if mktime fails, return 3 for conversion error
    }

    disarm_alarm();

    set_time(timestamp);

    if (ALAC)
        arm_alarm();

    xSemaphoreGive(rtc_mutex);

    return CLOCK_SUCCESS;
}

time_t clock_get_timestamp(void)
{
    xSemaphoreTake(rtc_mutex, portMAX_DELAY);
    time_t now = time(NULL);
    xSemaphoreGive(rtc_mutex);
    return now;
}

DateTime clock_get_date_time(void)
{
    xSemaphoreTake(rtc_mutex, portMAX_DELAY);

    time_t now = time(NULL);
    struct tm t;

    bool valid = now != (time_t)-1 && localtime_r(&now, &t);

    xSemaphoreGive(rtc_mutex);

    if (!valid) {
        DateTime invalid = {};
        return invalid;
    }

    DateTime dateTime;

    dateTime.year = t.tm_year + 1900;
    dateTime.month = t.tm_mon + 1;
    dateTime.day = t.tm_mday;
    dateTime.hours = t.tm_hour;
    dateTime.minutes = t.tm_min;
    dateTime.seconds = t.tm_sec;

    return dateTime;
}

AlarmConfig clock_get_alarm(void)
{
    xSemaphoreTake(rtc_mutex, portMAX_DELAY);

    AlarmConfig config = current_alarm;

    xSemaphoreGive(rtc_mutex);

    return config;
}

int clock_set_alarm(const AlarmConfig *config)
{
    if (!config ||
        !is_valid_time(config->hours, config->minutes, config->seconds))
        return CLOCK_INVALID_TIME;

    xSemaphoreTake(rtc_mutex, portMAX_DELAY);

    bool changed =
        current_alarm.hours != config->hours ||
        current_alarm.minutes != config->minutes ||
        current_alarm.seconds != config->seconds;

    if (changed) {
        disarm_alarm();

        current_alarm = *config;

        if (ALAC)
            arm_alarm();
    }

    xSemaphoreGive(rtc_mutex);

    return CLOCK_SUCCESS;
}

bool clock_is_alarm_enabled(void)
{
    xSemaphoreTake(rtc_mutex, portMAX_DELAY);

    bool enabled = ALAC;

    xSemaphoreGive(rtc_mutex);

    return enabled;
}

void clock_set_alarm_enabled(bool enabled)
{
<<<<<<< HEAD
    alac = enabled;
=======
    xSemaphoreTake(rtc_mutex, portMAX_DELAY);

    if (ALAC != enabled) {
        disarm_alarm();

        ALAC = enabled;

        if (ALAC)
            arm_alarm();
    }

    xSemaphoreGive(rtc_mutex);
>>>>>>> e7652eb7d2ecd509c27e11c925e7f86ba0c1c78e
}
