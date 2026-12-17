#ifndef SOUND_TASK_H
#define SOUND_TASK_H

#include "FreeRTOS.h"
#include "queue.h"

BaseType_t sound_task_init(UBaseType_t priority, QueueHandle_t alarm_queue);
void sound_set_config_enabled(bool enabled);

#endif