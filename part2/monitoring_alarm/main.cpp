#include "mbed.h"
#include "FreeRTOS.h"
#include "task.h"
#include "queue.h"
#include "src/temperature/temp_task.h"
<<<<<<< HEAD
#include "semphr.h"
#include "txCmdFRTOS/C12832/C12832.h" 
#include "rtc_service.h"
#include "src/console/ipc.h"
#include "bubble_task.h"
=======
#include "src/rtc/rtc_service.h"

DigitalOut led1(LED1);
DigitalOut led2(LED2);
Serial pc(USBTX, USBRX);
>>>>>>> e7652eb7d2ecd509c27e11c925e7f86ba0c1c78e

QueueHandle_t xQueue;

typedef struct {
    int  dx;
    int  dy;
    bool visible;
} BubbleMsg_t;


int  bx = 106, by = 15;     
bool bubbleVisible = true;


int h = 0, m = 0, s = 0;          // Relógio atual
float temp = 20.0f;               // Temperatura atual

int pmon = 5;                     // Período de monitorização (seg)
int tala = 3;                     // Duração do sinal de alarme PWM (seg)
int tlow = 15, thigh = 30;        // Limites de temperatura (ºC)

int alac = 0, alat = 0;           // Alarmes desativados inicialmente (ALAC, ALAT)
int alah = 12, alam = 0, alas = 0;// Hora do alarme do relógio (12:00:00)

int bl = 1;                       // Bubble Level ativo
int hb = 0;                       // Hit Bit inativo
int cs = 0;                       // Config Sound inativo

extern void monitor(void);

extern void hitbit(void);


Serial pc(USBTX, USBRX);
C12832 lcd(p5, p7, p6, p8, p11);

QueueHandle_t qTempReply;
QueueHandle_t qBubbleLCD;

SemaphoreHandle_t semHitBit;
SemaphoreHandle_t semAlarmClock;
SemaphoreHandle_t semAlarmTemp;
SemaphoreHandle_t semBubbleLv;
SemaphoreHandle_t semConfSound;

extern "C" void lcdShowTemp(float t)
{
    temp = t;
}

extern "C" void lcdBubbleDraw(int dx, int dy)
{
    if (qBubbleLCD == NULL) return;
    BubbleMsg_t msg = { dx, dy, true };
    xQueueOverwrite(qBubbleLCD, &msg); 
}

extern "C" void lcdBubbleClear(void)
{
    if (qBubbleLCD == NULL) return;
    BubbleMsg_t msg = { 0, 0, false };
    xQueueOverwrite(qBubbleLCD, &msg);
}

/*-------------------------------------------------------------------------+
| Function: my_fgets        (called from my_getline / monitor) 
+--------------------------------------------------------------------------*/ 
char* my_fgets(char* ln, int sz, FILE* f)
{
    int i = 0;
    char c;
    while (i < sz - 1) {
        c = pc.getc();
        if ((c == '\n') || (c == '\r')) {
            if (i == 0) continue; // Ignora \n sobrante após \r
            pc.printf("\r\n");
            break;
        }
        pc.putc(c); // Echo no terminal do PC
        ln[i++] = c;
    }
    ln[i] = '\0';
    return ln;
}

void ui_cmd_detetado(const char* nome_cmd)
{
    printf("%s foi detetado!\r\n", nome_cmd);

    lcd.set_auto_up(0);
    lcd.cls();
    lcd.locate(0, 11);
    lcd.printf("%s foi detetado", nome_cmd);
    lcd.copy_to_lcd();

}

void Uidisplay(void)
{
    DateTime dt = clock_get_date_time();
    bool atEn = tempAlarmEnabled();

    lcd.set_auto_up(0);
    lcd.fillrect(0, 0, 127, 31, 0);

    // Linha 1: Relógio (hh:mm:ss)
    lcd.locate(0, 0);
    lcd.printf("%02d:%02d:%02d", dt.hours, dt.minutes, dt.seconds);

    // Linha 2: Alarmes ativos (C = Clock, T = Temp)
    lcd.locate(0, 11);
    lcd.printf("A: %c%c", alac ? 'C' : ' ', atEn ? 'T' : ' ');

    // Linha 3: Temperatura
    lcd.locate(0, 22);
    lcd.printf("T(C)=%4.1f", (float)temp);

    // Separador e lado direito: Bubble Level
    lcd.line(82, 0, 82, 31, 1);
    lcd.rect(86, 1, 126, 30, 1);
    lcd.circle(106, 15, 4, 1);
    if (bubbleVisible) {
        lcd.fillcircle(bx, by, 2, 1);
    }
    lcd.copy_to_lcd();
}

void comtask(void *pvParameters)
{
    for (;;) {
        monitor(); 
    }
}

void LCDtaskcontroll(void *pvParameters)
{

    (void)pvParameters;
    BubbleMsg_t msg;

    for (;;) {
        if (xQueueReceive(qBubbleLCD, &msg, 0) == pdPASS) {
            bx = 106 + msg.dx;
            by = 15 + msg.dy;
            bubbleVisible = msg.visible;
        }
        Uidisplay();
        vTaskDelay(pdMS_TO_TICKS(100));
    }

}

void Hitbittask(void *pvParameters)
{

    for (;;) {
        if (xSemaphoreTake(semHitBit, portMAX_DELAY) == pdPASS)
            hitbit();
    }

}

int main( void ) {
    /* Perform any hardware setup necessary. */
//    prvSetupHardware();

    pc.baud(115200);

//    printf("Hello from mbed -- FreeRTOS / cmd\n");

    /* --- APPLICATION TASKS CAN BE CREATED HERE --- */

    xQueue = xQueueCreate( 3, sizeof( int32_t ) );
    qTempReply = xQueueCreate(1, sizeof(TempResp));
    qBubbleLCD = xQueueCreate(1, sizeof(BubbleMsg_t));

    SemaphoreHandle_t i2cMutex = xSemaphoreCreateMutex();

    if (qBubbleLCD == NULL) {
        printf("Erro ao criar qBubbleLCD\r\n");
        return 1;
    }

    if (bubbleTaskInit(tskIDLE_PRIORITY + 1, i2cMutex) != pdPASS) {
        printf("Erro ao inicializar tarefa Bubble Level\r\n");
        return 1;
    }

    semHitBit = xSemaphoreCreateBinary();
    semAlarmClock = xSemaphoreCreateBinary();
    semAlarmTemp = xSemaphoreCreateBinary();
    semBubbleLv = xSemaphoreCreateBinary();
    semConfSound = xSemaphoreCreateBinary();


    if (xQueue == NULL || i2cMutex == NULL) {
        printf("Failed to initialize queues or I2C mutex\n");
        return 1;
    }

    // Initialize the RTC before any task reads or writes its time.
    if (!clock_init(NULL)) {
        printf("Failed to initialize RTC\n");
        return 1;
    }

    // The sound task is not implemented yet; no alarm queue is connected.
    if (temp_task_init(tskIDLE_PRIORITY + 2, i2cMutex, NULL) != pdPASS) {
        printf("Failed to initialize temperature task\n");
        return 1;
    }
    
    xTaskCreate(comtask, "Task 1", 4 * configMINIMAL_STACK_SIZE, NULL, 1, NULL);
    xTaskCreate(LCDtaskcontroll, "Task 2", 4 * configMINIMAL_STACK_SIZE, NULL, 1, NULL);
    xTaskCreate(Hitbittask, "Task 3", 4 * configMINIMAL_STACK_SIZE, NULL, 1, NULL);

    
    /* Start the created tasks running. */
    vTaskStartScheduler();

    /* Execution will only reach here if there was insufficient heap to
    start the scheduler. */
    for( ;; );
    return 0;
}
