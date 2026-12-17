#include <stdio.h>
#include <stdint.h>
#include "FreeRTOS.h"
#include "task.h"
#include "queue.h"
#include "semphr.h"

#include "rtc_service.h"
#include "temp_task.h"
#include "sound_task.h"
#include "alarm_evt.h"
#include "bubble_task.h"
#include "console_task.h"
#include "lcd_task.h"
#include "hitbit_task.h"
#include "pwm.h"

int PMON = 5;                            // temperature monitoring period (s)
volatile int TALA = 3;                   // alarm sound duration (s)
int TLOW = 15;                           // lower temperature threshold (°C)
int THIGH = 30;                          // upper temperature threshold (°C)

uint8_t ALAC = 0;                        // clock alarm enabled
volatile bool ALAT = false;              // temperature alarm enabled
AlarmConfig CURRENT_ALARM = {12, 0, 0};  // clock alarm time (h, m, s)

volatile bool BL = true;                 // bubble level enabled
volatile int HB = 0;                     // hit bit enabled
volatile int CS = 0;                     // config sound enabled

int main(void)
{
    // Shared communication and synchronization resources
    QueueHandle_t alarm_queue = xQueueCreate(4, sizeof(AlarmEvt));
    SemaphoreHandle_t i2c_mutex = xSemaphoreCreateMutex();

    if (alarm_queue == NULL || i2c_mutex == NULL) {
        printf("Failed to initialize shared resources\r\n");
        return 1;
    }

    // initialize RTC before any task accesses it
    if (!clock_init(alarm_queue)) {
        printf("Failed to initialize RTC\r\n");
        return 1;
    }

    // initialize shared PWM
    if (!pwm_output_init()) {
        printf("Failed to initialize PWM\r\n");
        return 1;
    }

    // Sound task
    if (sound_task_init(tskIDLE_PRIORITY + 2, alarm_queue) != pdPASS) {
        printf("Failed to initialize sound task\r\n");
        return 1;
    }

    // Temperature task
    if (temp_task_init(tskIDLE_PRIORITY + 2, i2c_mutex, alarm_queue) != pdPASS) {
        printf("Failed to initialize temperature task\r\n");
        return 1;
    }

    // LCD task
    if (lcd_task_init(tskIDLE_PRIORITY + 1) != pdPASS) {
        printf("Failed to initialize LCD task\r\n");
        return 1;
    }

    // Bubble Level task
    if (bubble_task_init(tskIDLE_PRIORITY + 1, i2c_mutex) != pdPASS) {
        printf("Failed to initialize Bubble Level task\r\n");
        return 1;
    }

    // Console task
    if (console_task_init(tskIDLE_PRIORITY + 1) != pdPASS) {
        printf("Failed to initialize console task\r\n");
        return 1;
    }

    // Hit Bit task
    if (hitbit_task_init(tskIDLE_PRIORITY + 1) != pdPASS) {
        printf("Failed to initialize Hit Bit task\r\n");
        return 1;
    }

    vTaskStartScheduler();

    for (;;);

    return 0;
}
