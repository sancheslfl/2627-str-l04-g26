#include "mbed.h"
#include "FreeRTOS.h"
#include "task.h"
#include "queue.h"
#include "semphr.h"

#include "txCmdFRTOS/C12832/C12832.h"
#include "src/rtc/rtc_service.h"
#include "src/temperature/temp_task.h"
#include "src/sound/sound_task.h"
#include "src/alarm_evt.h"
#include "bubble_task.h"

Serial pc(USBTX, USBRX);
static C12832 lcd(p5, p7, p6, p8, p11);

uint8_t ALAC = 0;

volatile int tala = 3;
volatile int hb = 0;
volatile int cs = 0;

QueueHandle_t qTempReply;

SemaphoreHandle_t semHitBit;
SemaphoreHandle_t semConfSound;

static QueueHandle_t qBubbleLCD;

typedef struct {
    int dx;
    int dy;
    bool visible;
} BubbleMsg;

static int bx = 106, by = 15;
static bool bubble_visible = true;

static float temp = 0.0f;
static bool temperature_available = false;

extern void monitor(void);
extern void hitbit(void);

extern "C" void lcd_show_temp(float t)
{
    taskENTER_CRITICAL();

    temp = t;
    temperature_available = true;

    taskEXIT_CRITICAL();
}

extern "C" void lcdBubbleDraw(int dx, int dy)
{
    if (qBubbleLCD == NULL)
        return;

    BubbleMsg msg = {dx, dy, true};
    xQueueOverwrite(qBubbleLCD, &msg);
}

extern "C" void lcdBubbleClear(void)
{
    if (qBubbleLCD == NULL)
        return;

    BubbleMsg msg = {0, 0, false};
    xQueueOverwrite(qBubbleLCD, &msg);
}

char* my_fgets(char* ln, int sz, FILE* f)
{
    (void)f;

    int i = 0;
    char c;

    while (i < sz - 1) {
        c = pc.getc();

        if (c == '\n' || c == '\r') {
            if (i == 0)
                continue;

            pc.printf("\r\n");
            break;
        }

        pc.putc(c);
        ln[i++] = c;
    }

    ln[i] = '\0';
    return ln;
}

void ui_cmd_detetado(const char* nome_cmd)
{
    printf("%s foi detetado!\r\n", nome_cmd);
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

static void console_task(void *params)
{
    (void)params;

    for (;;) {
        monitor();
    }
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

static void hitbit_task(void *params)
{
    (void)params;

    for (;;) {
        if (xSemaphoreTake(semHitBit, portMAX_DELAY) == pdPASS)
            hitbit();
    }
}

int main(void)
{
    pc.baud(115200);

    // Shared communication and synchronization resources
    QueueHandle_t alarm_queue = xQueueCreate(4, sizeof(AlarmEvt));

    qTempReply = xQueueCreate(1, sizeof(TempResp));
    qBubbleLCD = xQueueCreate(1, sizeof(BubbleMsg));

    SemaphoreHandle_t i2c_mutex = xSemaphoreCreateMutex();

    semHitBit = xSemaphoreCreateBinary();
    semConfSound = xSemaphoreCreateBinary();

    if (alarm_queue == NULL ||
        qTempReply == NULL ||
        qBubbleLCD == NULL ||
        i2c_mutex == NULL ||
        semHitBit == NULL ||
        semConfSound == NULL) {
        printf("Failed to initialize shared resources\r\n");
        return 1;
    }

    // Initialize RTC before any task accesses it
    if (!clock_init(alarm_queue)) {
        printf("Failed to initialize RTC\r\n");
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

    // Bubble Level task
    if (bubbleTaskInit(tskIDLE_PRIORITY + 1, i2c_mutex) != pdPASS) {
        printf("Failed to initialize Bubble Level task\r\n");
        return 1;
    }

    // Console task
    if (xTaskCreate(console_task, "Console", 4 * configMINIMAL_STACK_SIZE, NULL, tskIDLE_PRIORITY + 1, NULL) != pdPASS) {
        printf("Failed to initialize console task\r\n");
        return 1;
    }

    // LCD task
    if (xTaskCreate(lcd_task, "LCD", 4 * configMINIMAL_STACK_SIZE, NULL, tskIDLE_PRIORITY + 1, NULL) != pdPASS) {
        printf("Failed to initialize LCD task\r\n");
        return 1;
    }

    // Hit Bit task
    if (xTaskCreate(hitbit_task, "Hit Bit", 4 * configMINIMAL_STACK_SIZE, NULL, tskIDLE_PRIORITY + 1, NULL) != pdPASS) {
        printf("Failed to initialize Hit Bit task\r\n");
        return 1;
    }

    vTaskStartScheduler();

    for (;;);

    return 0;
}