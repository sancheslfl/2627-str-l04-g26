#ifndef BUBBLE_TASK_H
#define BUBBLE_TASK_H

#include <stdbool.h>
#include "FreeRTOS.h"
#include "queue.h"
#include "semphr.h"

#ifdef __cplusplus
extern "C" {
#endif

/* Cria a tarefa Bubble Level.
   i2cMutex: o MESMO mutex do I2C usado pela tarefa da temperatura (LM75B e
   MMA7660 partilham p28/p27). O estado inicial é ATIVO (BL = 1). */
BaseType_t bubble_task_init(UBaseType_t priority, SemaphoreHandle_t i2cMutex);

/* Comando adbl 1/0 e leitura para o comando rts (chamáveis pela consola). */
void bubble_set_active(bool on);
bool bubble_is_active(void);

/* Ganchos do LCD (versões "weak" vazias em bubble_task.cpp; o dono do LCD
   define as verdadeiras). dx,dy = deslocamento da bolha em pixels, em relação
   ao centro da zona (positivo: dx para a direita, dy para baixo). */
void lcd_bubble_draw(int dx, int dy);
void lcd_bubble_clear(void);

#ifdef __cplusplus
}
#endif
#endif