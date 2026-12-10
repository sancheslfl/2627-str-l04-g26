#include "mbed.h"
#include "FreeRTOS.h"
#include "task.h"

DigitalOut myled1(LED1);
DigitalOut myled2(LED2);
DigitalOut myled3(LED3);
DigitalOut myled4(LED4);
DigitalIn pb(p14);

extern volatile int hb;

void display(int number)
{
    myled1 = (number) & 0x01;
    myled2 = (number >> 1) & 0x01;
    myled3 = (number >> 2) & 0x01;
    myled4 = (number >> 3) & 0x01;
}

void hitbit(void)
{
    unsigned int value = 0x12; // 10010

    while (hb) {
        value = value ^ pb;
        if (value == 0) {
            for (int i = 0; i < 5 && hb; ++i) {
                display(0x0F);
                vTaskDelay(pdMS_TO_TICKS(500));
                display(0);
                vTaskDelay(pdMS_TO_TICKS(250));
            }
            value = 0x12;
        }
        value = ((value & 0x01) << 3) | (value >> 1);
        display(value);
        vTaskDelay(pdMS_TO_TICKS(250));
    }

    display(0);
}