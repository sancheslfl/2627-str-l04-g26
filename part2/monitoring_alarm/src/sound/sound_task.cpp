#include "mbed.h"
#include "sound_task.h"
#include "task.h"
#include "alarm_evt.h"

static PwmOut buzzer(p26);

extern volatile int TALA;

static void sound_task(void *params)
{
    QueueHandle_t alarm_queue = (QueueHandle_t)params;
    AlarmEvt event;

    for (;;) {
        if (xQueueReceive(alarm_queue, &event,
                          portMAX_DELAY) == pdPASS) {

            int duration = TALA;
            if (duration == 0)
                continue;

            buzzer.write(0.5f);

            vTaskDelay(pdMS_TO_TICKS(duration * 1000));

            buzzer.write(0.0f);
        }
    }
}

BaseType_t sound_task_init(UBaseType_t priority,
                          QueueHandle_t alarm_queue)
{
    if (alarm_queue == NULL)
        return pdFAIL;

    buzzer.period_us(1000);
    buzzer.write(0.0f);

    return xTaskCreate(sound_task, "Sound",
                       configMINIMAL_STACK_SIZE,
                       alarm_queue, priority, NULL);
}