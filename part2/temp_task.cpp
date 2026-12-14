#include "FreeRTOS.h"
#include <string.h>
#include "mbed.h"
#include "LM75B.h"
#include "task.h"
#include "temp_task.h"

#define TEMP_TASK_STACK_WORDS   512     /* medir com uxTaskGetStackHighWaterMark */
#define TEMP_REQ_QUEUE_LEN      8       /* 1 pedido por cada comando da consola */
#define RGB_ACTIVE_LOW          1       /* confirmar na placa (ver notas) */

/* ---- Hardware (mbed Application Board) ---- */
static LM75B  sensor(p28, p27);
static PwmOut ledR(p23), ledG(p24), ledB(p25);
static bool   sensorOk = false; /* LM75B inicializado com sucesso */

/* ---- Estado: pertence SÓ a esta tarefa (excepto alarmEn, ver getter) ---- */
static QueueHandle_t     qReq;
static SemaphoreHandle_t mI2C;
static QueueHandle_t     qSound;

static int pmon  = TEMP_PMON_DEFAULT;
static int tlow  = TEMP_TLOW_DEFAULT;
static int thigh = TEMP_THIGH_DEFAULT;
static int alarmEn = 0;
static bool mmValid = false;  /* min/max válidos (verificação) */
static float recMin, recMax;
static time_t recMinWhen, recMaxWhen;

static float lastTemp = 0.0f;
static bool  haveLast = false;

extern "C" __attribute__((weak)) void lcdShowTemp(float t) { (void)t; }

bool tempAlarmEnabled(void) { return alarmEn; }

/* ---- LED RGB: azul (<=tlow) -> verde (meio) -> vermelho (>=thigh) ---- */
static void rgbWrite(float r, float g, float b)
{
#if RGB_ACTIVE_LOW 
    r = 1.0f - r; g = 1.0f - g; b = 1.0f - b;
#endif
    ledR = r; ledG = g; ledB = b;
}
/* ---- LED RGB: azul (<=tlow) -> verde (meio) -> vermelho (>=thigh) ---- */
static void setRgb(float t)
{
    float x;
    if (thigh <= tlow) {
        x = (t >= thigh) ? 1.0f : 0.0f;
    } else {
        x = (t - tlow) / (float)(thigh - tlow);
        if (x < 0.0f) x = 0.0f;
        if (x > 1.0f) x = 1.0f;
    }
    if (x < 0.5f) rgbWrite(0.0f, 2.0f * x,        1.0f - 2.0f * x);
    else          rgbWrite(2.0f * x - 1.0f, 2.0f - 2.0f * x, 0.0f);
}

/* ---- Registos min/max com timestamp do RTC ---- */
static void updateMinMax(float t)
{
    time_t now = time(NULL);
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
    if (!sensorOk) sensorOk = sensor.open(); /* Verificar inicialização do sensor */
    if (sensorOk)  t = sensor.temp();
    if (mI2C) xSemaphoreGive(mI2C);

    if (!sensorOk) return TEMP_ERR_SENSOR; /* se o sensor não estiver inicializado da erro */

    lastTemp = t; // guardar última amostra para a consola
    haveLast = true; // sinalizar que já temos uma amostra válida

    updateMinMax(t);
    setRgb(t);
    lcdShowTemp(t);

    if (alarmEn && qSound && (t < tlow || t > thigh)) {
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
            pmon = (int)rq->a;
            *lastSample = xTaskGetTickCount();   /* novo período conta a partir de agora */
        }
        break;

    case TREQ_GET_PARAMS:
        rs.pmon = pmon;  rs.tlow = tlow;  rs.thigh = thigh;
        rs.alarmEn = alarmEn;
        break;

    case TREQ_SET_THRESH:
        if (rq->a < 0 || rq->a > 50 || rq->b < 0 || rq->b > 50 || rq->a > rq->b) {
            rs.status = TEMP_ERR_RANGE;
        } else {
            tlow = (int)rq->a;
            thigh = (int)rq->b;
            if (haveLast) setRgb(lastTemp);      /* a cor depende dos limiares */
        }
        break;

    case TREQ_SET_ALARM:
        alarmEn = (rq->a != 0);
        break;
    }

    if (rq->reply) xQueueSend(rq->reply, &rs, 0);
}

/* ---- Tarefa ---- */
static void vTaskTemp(void *pv)
{
    (void)pv;
    TempReq  rq; /* pedido recebido */
    float    dummy;
    TickType_t lastSample = xTaskGetTickCount();

    sample(&dummy);                              /* primeira leitura no arranque */

    for (;;) {
        TickType_t wait = portMAX_DELAY;         /* pmon == 0: só a pedido */
        if (pmon > 0) {
            TickType_t period  = pdMS_TO_TICKS(pmon * 1000);
            TickType_t elapsed = xTaskGetTickCount() - lastSample;
            wait = (elapsed >= period) ? 0 : (period - elapsed);
        }

        if (xQueueReceive(qReq, &rq, wait) == pdTRUE)
            handle(&rq, &lastSample);

        if (pmon > 0) {
            TickType_t period = pdMS_TO_TICKS(pmon * 1000);
            if ((TickType_t)(xTaskGetTickCount() - lastSample) >= period) {
                lastSample += period;            /* sem deriva acumulada */
                sample(&dummy);
            }
        }
    }
}

/* ---- API pública ---- */
BaseType_t tempTaskInit(UBaseType_t priority,
                        SemaphoreHandle_t i2cMutex,
                        QueueHandle_t soundQueue)
{
    mI2C   = i2cMutex;
    qSound = soundQueue;
    qReq   = xQueueCreate(TEMP_REQ_QUEUE_LEN, sizeof(TempReq));
    if (qReq == NULL) return pdFAIL;
    return xTaskCreate(vTaskTemp, "Temp", TEMP_TASK_STACK_WORDS, NULL, priority, NULL);
}

BaseType_t tempCall(TempReqType type, int32_t a, int32_t b,
                    QueueHandle_t replyQ, TempResp *out, TickType_t wait)
{
    TempReq rq;
    rq.type = type;  rq.a = a;  rq.b = b;  rq.reply = replyQ;

    if (replyQ) xQueueReset(replyQ);             /* descarta respostas atrasadas */
    if (xQueueSend(qReq, &rq, wait) != pdTRUE) return pdFALSE;
    if (replyQ == NULL || out == NULL) return pdTRUE;
    return xQueueReceive(replyQ, out, wait);
}




