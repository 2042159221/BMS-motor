/**
 * @file task_battery.h
 */
#ifndef TASK_BATTERY_H
#define TASK_BATTERY_H

#include "FreeRTOS.h"
#include "task.h"

#ifdef __cplusplus
extern "C" {
#endif

void task_battery_entry(void *arg);

#ifdef __cplusplus
}
#endif

#endif /* TASK_BATTERY_H */
