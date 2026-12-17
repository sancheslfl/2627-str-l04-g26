#ifndef HITBIT_TASK_H
#define HITBIT_TASK_H

#include "FreeRTOS.h"

BaseType_t hitbit_task_init(UBaseType_t priority);
bool hitbit_is_active(void);
void hitbit_set_active(bool enabled);

#endif
