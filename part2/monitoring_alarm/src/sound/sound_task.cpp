#include "mbed.h"
#include "sound_task.h"
#include "task.h"
#include "alarm_evt.h"
#include "pwm.h"

// note analog input measures a voltage
static AnalogIn pot1(p19);
static AnalogIn pot2(p20);

extern volatile int TALA;
extern volatile int CS;

static void sound_task(void *params)
{
    QueueHandle_t alarm_queue = (QueueHandle_t)params;
    AlarmEvt event;

    int period_us = PWM_DEFAULT_PERIOD_US;
    float duty_cycle = 0.5f;

    for (;;) {
        BaseType_t received = xQueueReceive(
            alarm_queue, &event, pdMS_TO_TICKS(100));

        if (CS) {
            period_us = 250 + (int)(pot1.read() * 1750.0f);     // converts the potentiometer reading into a period between 250 and 2000 ms
            duty_cycle = 0.05f + pot2.read() * 0.9f;            // converts to values between 5% and 95%
        }

        if (received != pdPASS)
            continue;

        int duration = TALA;

        if (duration == 0)
            continue;

        pwm_set_buzzer(period_us, duty_cycle);

        vTaskDelay(pdMS_TO_TICKS(duration * 1000));

        pwm_set_buzzer(period_us, 0.0f);
    }
}

BaseType_t sound_task_init(UBaseType_t priority,
                          QueueHandle_t alarm_queue)
{
    if (alarm_queue == NULL)
        return pdFAIL;

    return xTaskCreate(sound_task, "Sound",
                       configMINIMAL_STACK_SIZE,
                       alarm_queue, priority, NULL);
}