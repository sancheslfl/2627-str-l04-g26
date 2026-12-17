#include "mbed.h"
#include "lcd_task.h"
#include "task.h"
#include "queue.h"
#include "C12832.h"
#include "rtc_service.h"
#include "temp_task.h"
#include "bubble_task.h"

static C12832 lcd(p5, p7, p6, p8, p11);

static QueueHandle_t qBubbleLCD;

typedef struct {
    int dx;
    int dy;
    bool visible;
} BubbleMsg;

static int bx = 106, by = 15;
static bool bubble_visible = false;

static float temp = 0.0f;
static bool temperature_available = false;

extern "C" void lcd_show_temp(float t)
{
    taskENTER_CRITICAL();

    temp = t;
    temperature_available = true;

    taskEXIT_CRITICAL();
}

extern "C" void lcd_bubble_draw(int dx, int dy)
{
    if (qBubbleLCD == NULL)
        return;

    BubbleMsg msg = {dx, dy, true};
    xQueueOverwrite(qBubbleLCD, &msg);
}

extern "C" void lcd_bubble_clear(void)
{
    if (qBubbleLCD == NULL)
        return;

    BubbleMsg msg = {0, 0, false};
    xQueueOverwrite(qBubbleLCD, &msg);
}

static void ui_display(void)
{
    DateTime dt = clock_get_date_time();

    bool clock_alarm_enabled = clock_is_alarm_enabled();
    bool temp_alarm_enabled = temp_is_alarm_enabled();

    taskENTER_CRITICAL();

    float current_temp = temp;
    bool has_temp = temperature_available;

    taskEXIT_CRITICAL();

    lcd.set_auto_up(0);
    lcd.fillrect(0, 0, 127, 31, 0);

    // Clock
    lcd.locate(0, 0);
    lcd.printf("%02d:%02d:%02d",
               dt.hours, dt.minutes, dt.seconds);

    // Active alarms
    lcd.locate(0, 11);
    lcd.printf("A: %c%c",
               clock_alarm_enabled ? 'C' : ' ',
               temp_alarm_enabled ? 'T' : ' ');

    // Temperature
    lcd.locate(0, 22);

    if (has_temp)
        lcd.printf("T(C)=%4.1f", current_temp);
    else
        lcd.printf("T(C)=--");

    // Bubble Level
    lcd.line(82, 0, 82, 31, 1);
    lcd.rect(86, 1, 126, 30, 1);
    lcd.circle(106, 15, 4, 1);

    if (bubble_visible)
        lcd.fillcircle(bx, by, 2, 1);

    lcd.copy_to_lcd();
}

static void lcd_task(void *params)
{
    (void)params;

    BubbleMsg msg;

    for (;;) {
        if (xQueueReceive(qBubbleLCD, &msg, 0) == pdPASS) {
            bx = 106 + msg.dx;
            by = 15 + msg.dy;
            bubble_visible = msg.visible;
        }

        ui_display();

        vTaskDelay(pdMS_TO_TICKS(100));
    }
}

BaseType_t lcd_task_init(UBaseType_t priority)
{
    qBubbleLCD = xQueueCreate(1, sizeof(BubbleMsg));
    if (qBubbleLCD == NULL)
        return pdFAIL;

    return xTaskCreate(lcd_task, "LCD", 4 * configMINIMAL_STACK_SIZE,
                       NULL, priority, NULL);
}
