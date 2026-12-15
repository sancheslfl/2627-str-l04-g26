
#include "mbed.h"
#include "FreeRTOS.h"
#include "task.h"

#include "rtc/rtc_service.h"
#include "alarm_events.h"

uint8_t ALAC = 0;

static Serial pc(USBTX, USBRX);
static DigitalOut alarm_led(LED1);

static void rtc_test_task(void *params)
{
    DateTime dateTime = {2026, 12, 7, 11, 59, 50};
    AlarmConfig alarm = {12, 0, 0};

    // Configure the clock and alarm for testing.
    if (clock_set_date_time(&dateTime) != CLOCK_SUCCESS ||
        clock_set_alarm(&alarm) != CLOCK_SUCCESS) {
        pc.printf("RTC configuration failed\r\n");

        while (true)
            vTaskDelay(pdMS_TO_TICKS(1000));
    }

    clock_set_alarm_enabled(true);

    pc.printf("RTC initialized successfully\r\n");
    pc.printf("Alarm configured for 12:00:00\r\n");

    while (true) {
        DateTime now = clock_get_date_time();

        pc.printf("%02d/%02d/%04d %02d:%02d:%02d\r\n",
                  now.day, now.month, now.year,
                  now.hours, now.minutes, now.seconds);

        uint32_t events;

        // Wait for an alarm notification for up to one second.
        if (xTaskNotifyWait(0, ALARM_CLOCK, &events,
                            pdMS_TO_TICKS(1000)) == pdTRUE) {
            if (events & ALARM_CLOCK) {
                alarm_led = 1;
                pc.printf("CLOCK ALARM TRIGGERED!\r\n");
            }
        }
    }
}

int main()
{
    pc.baud(115200);
    alarm_led = 0;

    TaskHandle_t test_task;

    // Create a temporary task that receives RTC alarm notifications.
    if (xTaskCreate(rtc_test_task, "RTC Test", 512, NULL,
                    tskIDLE_PRIORITY + 1, &test_task) != pdPASS) {
        pc.printf("Failed to create RTC test task\r\n");
        return 1;
    }

    if (!clock_init(test_task)) {
        pc.printf("Failed to initialize RTC\r\n");
        return 1;
    }

    vTaskStartScheduler();

    while (true);
}
