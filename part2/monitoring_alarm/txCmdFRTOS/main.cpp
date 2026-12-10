#include "mbed.h"
#include "C12832.h"
#include "FreeRTOS.h"
#include "task.h"
#include "semphr.h"
#include "queue.h"
#include "ipc.h"
#include <stdio.h>

extern void hitbit(void);

DigitalOut led1(LED1);
DigitalOut led2(LED2);
Serial pc(USBTX, USBRX);
C12832 lcd(p5, p7, p6, p8, p11);

QueueHandle_t qToP1;
QueueHandle_t qToP2;

SemaphoreHandle_t semHitBit;
SemaphoreHandle_t semAlarmClock;
SemaphoreHandle_t semAlarmTemp;
SemaphoreHandle_t semBubbleLv;
SemaphoreHandle_t semConfSound;



int h = 0, m = 0, s = 0;          // Relógio atual
float temp = 20.0f;               // Temperatura atual
int bx = 106, by = 15;            // Posição da bolha no LCD

int pmon = 5;                     // Período de monitorização (seg)
int tala = 3;                     // Duração do sinal de alarme PWM (seg)
int tlow = 15, thigh = 30;        // Limites de temperatura (ºC)

int alac = 0, alat = 0;           // Alarmes desativados inicialmente (ALAC, ALAT)
int alah = 12, alam = 0, alas = 0;// Hora do alarme do relógio (12:00:00)

int bl = 1;                       // Bubble Level ativo
int hb = 0;                       // Hit Bit inativo
int cs = 0;                       // Config Sound inativo

// Ligação C <-> C++ com monitor.c e comando.c
extern void monitor(void);
char* my_fgets(char* ln, int sz, FILE* f);
void ui_cmd_detetado(const char* nome_cmd);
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

void Uidisplay(void)
{
    lcd.set_auto_up(0);
    lcd.fillrect(0, 0, 127, 31, 0); // Limpa só o buffer em RAM, sem enviar ao LCD

    // Linha 1: Relógio (hh:mm:ss)
    lcd.locate(0, 0);
    lcd.printf("%02d:%02d:%02d", h, m, s);

    // Linha 2: Alarmes
    lcd.locate(0, 11);
    lcd.printf("A: %c%c", alac ? 'C' : ' ', alat ? 'T' : ' ');

    // Linha 3: Temperatura
    lcd.locate(0, 22);
    lcd.printf("T(C)=%4.1f", temp);

    // Separador e lado direito: Bubble Level
    lcd.line(82, 0, 82, 31, 1);
    lcd.rect(86, 1, 126, 30, 1);
    lcd.circle(106, 15, 4, 1);
    lcd.fillcircle(bx, by, 2, 1);

    lcd.copy_to_lcd(); // Só envia para o ecrã aqui, já tudo desenhado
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

void comtask(void *pvParameters)
{
    for (;;) {
        monitor(); 
    }
}

void LCDtaskcontroll(void *pvParameters)
{

    for (;;) {
        Uidisplay();
    }

}

void Hitbittask(void *pvParameters)
{

    for (;;) {
        if (xSemaphoreTake(semHitBit, portMAX_DELAY) == pdPASS)
            hitbit();
    }

}

int main(void)
{
    pc.baud(115200);

    qToP1 = xQueueCreate(10, sizeof(Mensagem_t));
    qToP2 = xQueueCreate(10, sizeof(Mensagem_t));

    semHitBit = xSemaphoreCreateBinary();
    semAlarmClock = xSemaphoreCreateBinary();
    semAlarmTemp = xSemaphoreCreateBinary();
    semBubbleLv = xSemaphoreCreateBinary();
    semConfSound = xSemaphoreCreateBinary();


    // 4*configMINIMAL_STACK_SIZE para suportar LCD + printf com float + monitor
    xTaskCreate(comtask, "Task 1", 4 * configMINIMAL_STACK_SIZE, NULL, 1, NULL);
    xTaskCreate(LCDtaskcontroll, "Task 2", 4 * configMINIMAL_STACK_SIZE, NULL, 1, NULL);
    xTaskCreate(Hitbittask, "Task 3", 4 * configMINIMAL_STACK_SIZE, NULL, 1, NULL);

    vTaskStartScheduler();

    for (;;);
    return 0;
}