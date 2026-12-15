#include <math.h>
#include "mbed.h"
#include "txCmdFRTOS/MMA7660.h"
#include "FreeRTOS.h"      /* tem de vir ANTES de task.h */
#include "task.h"
#include "bubble_task.h"

#define BUBBLE_PERIOD_MS      100     /* 10 atualizações por segundo */
#define BUBBLE_MAX_OFFSET     12      /* pixels para 1 g */

/* Orientação: se a bolha andar ao contrário, troca o sinal (1 <-> -1);
   se X e Y estiverem trocados, põe BUBBLE_SWAP_XY a 1. Testa na placa. */
#define BUBBLE_SIGN_X         -1
#define BUBBLE_SIGN_Y         1
#define BUBBLE_SWAP_XY        0

/* 1 = não lê o acelerómetro: a bolha anda numa circunferência */
#ifndef BUBBLE_SIMULATE
#define BUBBLE_SIMULATE       0
#endif

#ifndef BUBBLE_TASK_STACK_WORDS
#define BUBBLE_TASK_STACK_WORDS 512
#endif

static MMA7660 acc(p28, p27);

static SemaphoreHandle_t mI2C    = NULL;
static SemaphoreHandle_t semWake = NULL;       /* acorda a tarefa quando é reativada */
static volatile bool     active  = true;       /* BL = 1 */

extern "C" __attribute__((weak)) void lcdBubbleDraw(int dx, int dy) { (void)dx; (void)dy; }
extern "C" __attribute__((weak)) void lcdBubbleClear(void) {}

void bubbleSetActive(bool on)
{
    if (on == active) return;
    active = on;
    if (on && semWake) xSemaphoreGive(semWake);
}

bool bubbleIsActive(void) { return active; }

/* g (limitado a +-1) -> pixels */
static int toPixels(float g)
{
    if (g >  1.0f) g =  1.0f;
    if (g < -1.0f) g = -1.0f;
    float p = g * BUBBLE_MAX_OFFSET;
    return (int)(p >= 0.0f ? p + 0.5f : p - 0.5f);
}

/* Devolve false se não conseguiu ler (sensor não responde). */
static bool readTilt(float *gx, float *gy)
{
#if BUBBLE_SIMULATE
    static float ang = 0.0f;
    ang += 0.2f;
    *gx = 0.8f * cosf(ang);
    *gy = 0.8f * sinf(ang);
    return true;
#else
    float v[3];
    bool ok;

    if (mI2C) xSemaphoreTake(mI2C, portMAX_DELAY);
    ok = acc.testConnection();            /* evita ficar preso se o sensor faltar */
    if (ok) acc.readData(v);              /* X, Y, Z numa só leitura (em g) */
    if (mI2C) xSemaphoreGive(mI2C);

    if (!ok) return false;
#if BUBBLE_SWAP_XY
    *gx = v[1];  *gy = v[0];
#else
    *gx = v[0];  *gy = v[1];
#endif
    return true;
#endif
}

static void vTaskBubble(void *pv)
{
    (void)pv;
    TickType_t lastWake = xTaskGetTickCount();
    bool drawn = false;
    int  lastDx = 0, lastDy = 0;

    for (;;) {
        if (!active) {
            if (drawn) { lcdBubbleClear(); drawn = false; }
            xSemaphoreTake(semWake, portMAX_DELAY);     /* dorme até adbl 1 */
            lastWake = xTaskGetTickCount();
            continue;
        }

        vTaskDelayUntil(&lastWake, pdMS_TO_TICKS(BUBBLE_PERIOD_MS));
        if (!active) continue;

        float gx, gy;
        if (!readTilt(&gx, &gy)) continue;

        int dx = BUBBLE_SIGN_X * toPixels(gx);
        int dy = BUBBLE_SIGN_Y * toPixels(gy);

        if (!drawn || dx != lastDx || dy != lastDy) {   /* só redesenha se mudou */
            lcdBubbleDraw(dx, dy);
            drawn = true;
            lastDx = dx;
            lastDy = dy;
        }
    }
}

BaseType_t bubbleTaskInit(UBaseType_t priority, SemaphoreHandle_t i2cMutex)
{
    mI2C    = i2cMutex;
    semWake = xSemaphoreCreateBinary();
    if (semWake == NULL) return pdFAIL;
    return xTaskCreate(vTaskBubble, "Bubble", BUBBLE_TASK_STACK_WORDS, NULL, priority, NULL);
}