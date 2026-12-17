#include <string.h>
#include "mbed.h"
#include "LM75B.h"
#include "FreeRTOS.h"
#include "task.h"
#include "temp_task.h"
#include "rtc_service.h"

#define TEMP_TASK_STACK_WORDS   512     /* medir com uxTaskGetStackHighWaterMark */
#define TEMP_REQ_QUEUE_LEN      9        /* 1 pedido por cada comando da consola + 1 extra */
#define RGB_ACTIVE_LOW          1       /* confirmar na placa (ver notas) */

/* ---- Hardware (mbed Application Board) ---- */
static LM75B  sensor(p28, p27);
static PwmOut ledR(p23), ledG(p24), ledB(p25);
static bool   sensorOk = false; /* LM75B inicializado com sucesso */

/* ---- Estado: pertence SÓ a esta tarefa (excepto ALAT, ver getter) ---- */
static QueueHandle_t     qReq;
static SemaphoreHandle_t mI2C;
static QueueHandle_t     qSound;

extern int PMON;
extern int TLOW;
extern int THIGH;
extern volatile bool ALAT;
static bool   mmValid = false;  
static float  recMin, recMax;
static time_t recMinWhen, recMaxWhen;

static float lastTemp = 0.0f;
static bool  haveLast = false;

extern "C" __attribute__((weak)) void lcd_show_temp(float t) { (void)t; }

bool temp_is_alarm_enabled(void) { return ALAT; }

/* ---- LED RGB: azul (<=TLOW) -> verde (meio) -> vermelho (>=THIGH) ---- */
static void rgb_write(float r, float g, float b)
{
#if RGB_ACTIVE_LOW
    r = 1.0f - r; g = 1.0f - g; b = 1.0f - b;
#endif
    ledR = r; ledG = g; ledB = b;
}

static void set_rgb(float t)
{
    float x;
    if (THIGH <= TLOW) {
        x = (t >= THIGH) ? 1.0f : 0.0f;
    } else {
        x = (t - TLOW) / (float)(THIGH - TLOW);
        if (x < 0.0f) x = 0.0f;
        if (x > 1.0f) x = 1.0f;
    }
    if (x < 0.5f) rgb_write(0.0f,        2.0f * x,        1.0f - 2.0f * x);
    else          rgb_write(2.0f * x - 1.0f, 2.0f - 2.0f * x, 0.0f);
}

/* ---- Registos min/max com timestamp do RTC ---- */
static void update_min_max(float t)
{
    time_t now = clock_get_timestamp();
    if (!mmValid) {
        recMin = recMax = t;
        recMinWhen = recMaxWhen = now;
        mmValid = true;
        return;
    }
    if (t > recMax) { recMax = t; recMaxWhen = now; }
    if (t < recMin) { recMin = t; recMinWhen = now; }
}

/* ---- Uma amostragem completa (periódica ou a pedido) ---- */
static int sample(float *out)
{
    float t = 0.0f;

    if (mI2C) xSemaphoreTake(mI2C, portMAX_DELAY);
    if (!sensorOk) sensorOk = sensor.open();
    if (sensorOk)  t = sensor.temp();
    if (mI2C) xSemaphoreGive(mI2C);

    if (!sensorOk) return TEMP_ERR_SENSOR;

    lastTemp = t;
    haveLast = true;

    update_min_max(t);
    set_rgb(t);
    lcd_show_temp(t);

    if (ALAT && qSound && (t < TLOW || t > THIGH)) {
        AlarmEvt e = ALARM_EVT_TEMP;
        xQueueSend(qSound, &e, 0);          /* nunca bloquear aqui */
    }

    *out = t;
    return TEMP_OK;
}

/* ---- Tratamento de um pedido ---- */
static void handle(const TempReq *rq, TickType_t *lastSample)
{
    TempResp rs;
    memset(&rs, 0, sizeof rs);
    rs.type   = rq->type;
    rs.status = TEMP_OK;

    switch (rq->type) {
    case TREQ_READ:
        rs.status = sample(&rs.temp);
        break;

    case TREQ_GET_MINMAX:
        rs.hasMinMax = mmValid;
        rs.tmin = recMin;  rs.tminWhen = recMinWhen;
        rs.tmax = recMax;  rs.tmaxWhen = recMaxWhen;
        break;

    case TREQ_CLEAR_MINMAX:
        mmValid = false;
        break;

    case TREQ_SET_PMON:
        if (rq->a < 0 || rq->a > 99) {
            rs.status = TEMP_ERR_RANGE;
        } else {
            PMON = (int)rq->a;
            *lastSample = xTaskGetTickCount();   /* novo período conta a partir de agora */
        }
        break;

    case TREQ_GET_PARAMS:
        rs.pmon = PMON;  rs.tlow = TLOW;  rs.thigh = THIGH;
        rs.alarmEn = ALAT;
        break;

    case TREQ_SET_THRESH:
        if (rq->a < 0 || rq->a > 50 || rq->b < 0 || rq->b > 50 || rq->a > rq->b) {
            rs.status = TEMP_ERR_RANGE;
        } else {
            TLOW = (int)rq->a;
            THIGH = (int)rq->b;
            if (haveLast) set_rgb(lastTemp);      /* a cor depende dos limiares */
        }
        break;

    case TREQ_SET_ALARM:
        ALAT = (rq->a != 0);
        break;
    }

    if (rq->reply) xQueueSend(rq->reply, &rs, 0);
}

/* ---- Tarefa ---- */
static void temp_task(void *pv)
{
    (void)pv;
    TempReq  rq; /* pedido recebido */
    float    dummy;
    TickType_t lastSample = xTaskGetTickCount();

    sample(&dummy);                              /* primeira leitura no arranque */

    for (;;) {
        TickType_t wait = portMAX_DELAY;         /* PMON == 0: só a pedido */
        if (PMON > 0) {
            TickType_t period  = pdMS_TO_TICKS(PMON * 1000);
            TickType_t elapsed = xTaskGetTickCount() - lastSample;
            wait = (elapsed >= period) ? 0 : (period - elapsed);
        }

        if (xQueueReceive(qReq, &rq, wait) == pdTRUE)
            handle(&rq, &lastSample);

        if (PMON > 0) {
            TickType_t period = pdMS_TO_TICKS(PMON * 1000);
            if ((TickType_t)(xTaskGetTickCount() - lastSample) >= period) {
                lastSample += period;            /* sem deriva acumulada */
                sample(&dummy);
            }
        }
    }
}

/* ---- API pública ---- */
BaseType_t temp_task_init(UBaseType_t priority,
                        SemaphoreHandle_t i2cMutex,
                        QueueHandle_t soundQueue)
{
    mI2C   = i2cMutex;
    qSound = soundQueue;
    qReq   = xQueueCreate(TEMP_REQ_QUEUE_LEN, sizeof(TempReq));
    if (qReq == NULL) return pdFAIL;
    return xTaskCreate(temp_task, "Temp", TEMP_TASK_STACK_WORDS, NULL, priority, NULL);
}

BaseType_t temp_call(TempReqType type, int32_t a, int32_t b,
                    QueueHandle_t replyQ, TempResp *out, TickType_t wait)
{
    TempReq rq;
    rq.type = type;  rq.a = a;  rq.b = b;  rq.reply = replyQ;

    if (replyQ) xQueueReset(replyQ);             /* descarta respostas atrasadas */
    if (xQueueSend(qReq, &rq, wait) != pdTRUE) return pdFALSE;
    if (replyQ == NULL || out == NULL) return pdTRUE;
    return xQueueReceive(replyQ, out, wait);
}




