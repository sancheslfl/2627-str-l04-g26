#ifndef IPC_H
#define IPC_H

#include "FreeRTOS.h"
#include "queue.h"

typedef struct {
    char tipo;
    int a1;
    int a2;
    int a3;
} Mensagem_t;

extern QueueHandle_t qToP1; // Podes criar uma por destino (qToP1, qToP2, etc.)
extern QueueHandle_t qToP2;

#endif