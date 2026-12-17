#include "AnalogIn.h"
#include "sound_task.h"
#include "task.h"
#include "alarm_evt.h"
#include "pwm.h"

static mbed::AnalogIn pot1(p19);
static mbed::AnalogIn pot2(p20);

static QueueHandle_t sound_queue;

extern volatile int TALA;
extern volatile int CS;

void sound_set_config_enabled(bool enabled)
{
    if (CS == enabled)
        return;

    CS = enabled;

    AlarmEvt event = SOUND_EVT_CONFIG_CHANGED;
    xQueueSend(sound_queue, &event, 0);
}

static void sound_task(void *params)
{
    (void)params;

    AlarmEvt event;

    int period_us = PWM_DEFAULT_PERIOD_US;
    float duty_cycle = 0.5f;

    for (;;) {
        TickType_t wait = CS
            ? pdMS_TO_TICKS(100)
            : portMAX_DELAY;

        BaseType_t received = xQueueReceive(
            sound_queue, &event, wait);

        if (CS) {
            period_us = 250 + (int)(pot1.read() * 1750.0f);     // converts the potentiometer reading into a period between 250 and 2000 us
            duty_cycle = 0.05f + pot2.read() * 0.9f;            // converts to values between 5% and 95%
        }

        if (received != pdPASS ||
            event == SOUND_EVT_CONFIG_CHANGED)
            continue;

        int duration = TALA;

        if (duration == 0)
            continue;

        pwm_set_buzzer(period_us, duty_cycle);

        vTaskDelay(pdMS_TO_TICKS(duration * 1000));

        pwm_set_buzzer(period_us, 0.0f);
    }
}

BaseType_t sound_task_init(UBaseType_t priority, QueueHandle_t alarm_queue)
{
    if (alarm_queue == NULL)
        return pdFAIL;

    sound_queue = alarm_queue;

    return xTaskCreate(sound_task, "Sound",
                       configMINIMAL_STACK_SIZE,
                       NULL, priority, NULL);
}