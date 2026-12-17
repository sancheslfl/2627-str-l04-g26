#include "DigitalIn.h"
#include "DigitalOut.h"
#include "FreeRTOS.h"
#include "task.h"
#include "semphr.h"
#include "hitbit_task.h"

mbed::DigitalOut myled1(LED1);
mbed::DigitalOut myled2(LED2);
mbed::DigitalOut myled3(LED3);
mbed::DigitalOut myled4(LED4);
mbed::DigitalIn pb(p14);

extern volatile int HB;

static SemaphoreHandle_t semHitBit;

static void display_bits(int number)
{
    myled1 = (number) & 0x01;
    myled2 = (number >> 1) & 0x01;
    myled3 = (number >> 2) & 0x01;
    myled4 = (number >> 3) & 0x01;
}

static void hitbit(void)
{
    unsigned int value = 0x02; // 0010: four-bit initial pattern
    bool last_sample = pb.read() != 0;
    bool pressed = last_sample;
    TickType_t last_rotation = xTaskGetTickCount();

    display_bits(value);

    while (HB) {
        bool sample = pb.read() != 0;

        // Two consecutive samples debounce the joystick button.
        if (sample == last_sample && sample != pressed) {
            pressed = sample;
            if (pressed)
                value ^= 0x08; // Toggle LED4 only, once per press.
        }
        last_sample = sample;
        if (value == 0) {
            for (int i = 0; i < 3 && HB; ++i) {
                display_bits(0x0F);
                vTaskDelay(pdMS_TO_TICKS(500));
                display_bits(0);
                vTaskDelay(pdMS_TO_TICKS(250));
            }
            value = 0x02;
            last_rotation = xTaskGetTickCount();
        }
        if (xTaskGetTickCount() - last_rotation >= pdMS_TO_TICKS(250)) {
            value = ((value & 0x01) << 3) | (value >> 1);
            last_rotation = xTaskGetTickCount();
        }
        display_bits(value);
        vTaskDelay(pdMS_TO_TICKS(10));
    }

    display_bits(0);
}

static void hitbit_task(void *params)
{
    (void)params;

    for (;;) {
        if (xSemaphoreTake(semHitBit, portMAX_DELAY) == pdPASS)
            hitbit();
    }
}

BaseType_t hitbit_task_init(UBaseType_t priority)
{
    semHitBit = xSemaphoreCreateBinary();
    if (semHitBit == NULL)
        return pdFAIL;

    return xTaskCreate(hitbit_task, "Hit Bit", 4 * configMINIMAL_STACK_SIZE,
                       NULL, priority, NULL);
}

bool hitbit_is_active(void)
{
    return HB != 0;
}

void hitbit_set_active(bool enabled)
{
    if (hitbit_is_active() == enabled)
        return;

    HB = enabled;
    if (enabled)
        xSemaphoreGive(semHitBit);
}
