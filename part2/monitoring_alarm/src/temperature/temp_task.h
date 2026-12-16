#ifndef TEMP_TASK_H
#define TEMP_TASK_H

#include <stdint.h>
#include <stdbool.h>
#include <time.h>
#include "FreeRTOS.h"
#include "queue.h"
#include "semphr.h"
#include "alarm_evt.h"

#ifdef __cplusplus
extern "C" {
#endif

/* Valores iniciais (enunciado) */
#define TEMP_PMON_DEFAULT    5
#define TEMP_TLOW_DEFAULT   25
#define TEMP_THIGH_DEFAULT  30

/* Códigos de estado das respostas */
#define TEMP_OK            0
#define TEMP_ERR_RANGE    -1   /* argumento fora do intervalo */
#define TEMP_ERR_SENSOR   -2   /* LM75B não responde          */

/* Pedidos aceites pela tarefa (comando da consola entre parênteses) */
typedef enum {
    TREQ_READ,           /* (rt)        a = -                 */
    TREQ_GET_MINMAX,     /* (rmm)                              */
    TREQ_CLEAR_MINMAX,   /* (cmm)                              */
    TREQ_SET_PMON,       /* (mmp)       a = p  [0..99]         */
    TREQ_GET_PARAMS,     /* (rp / rai)  devolve pmon,tlow,thigh,alarmEn */
    TREQ_SET_THRESH,     /* (sat)       a = tl, b = th [0..50] */
    TREQ_SET_ALARM       /* (adat)      a = 1/0                */
} TempReqType;

typedef struct {
    TempReqType   type;
    int32_t       a, b;
    QueueHandle_t reply;     /* fila de resposta do pedinte (item = TempResp); pode ser NULL */
} TempReq;

typedef struct {
    TempReqType type;
    int         status;                 /* TEMP_OK ou TEMP_ERR_* */
    float       temp;                   /* TREQ_READ */
    bool        hasMinMax;              /* TREQ_GET_MINMAX */
    float       tmin, tmax;
    time_t      tminWhen, tmaxWhen;
    int         pmon, tlow, thigh;      /* TREQ_GET_PARAMS */
    bool        alarmEn;
} TempResp;

/* Cria fila de pedidos e tarefa. i2cMutex: mutex partilhado do barramento I2C
   (LM75B e MMA7660 usam p28/p27); pode ser NULL só em testes isolados.
   soundQueue: fila de AlarmEvt da tarefa Som; pode ser NULL (sem alarmes). */
BaseType_t temp_task_init(UBaseType_t priority,
                        SemaphoreHandle_t i2cMutex,
                        QueueHandle_t soundQueue);

/* Envia um pedido e espera a resposta em replyQ (fila de 1 item TempResp,
   criada e usada só por quem chama). Devolve pdTRUE se recebeu resposta. */
BaseType_t temp_call(TempReqType type, int32_t a, int32_t b,
                    QueueHandle_t replyQ, TempResp *out, TickType_t wait);

/* Para o LCD mostrar a letra T (leitura de 1 byte, atómica no Cortex-M3) */
bool temp_is_alarm_enabled(void);

/* Gancho do LCD: o dono do LCD define esta função (a versão aqui é "weak"). */
void lcd_show_temp(float t);

#ifdef __cplusplus
}
#endif
#endif
