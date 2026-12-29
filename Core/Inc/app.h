#pragma once
#include <stdbool.h>
#include "main.h"
#include "cmsis_os.h"
#include "task.h"
#include "queue.h"

typedef enum { ST_NORMAL, ST_WARNING, ST_CRITICAL, ST_FAULT } state_t;
typedef struct { uint16_t gas_mv; int16_t temp_dC; uint8_t faults; } sample_t;
typedef struct { sample_t s; state_t state; bool warming; } status_t;

#define FLT_GAS      1u
#define FLT_TEMP     2u
#define FLT_ADC      4u

#define ALIVE_SENSOR (1u << 0)
#define ALIVE_ALARM  (1u << 1)
#define ALIVE_ALL    (ALIVE_SENSOR | ALIVE_ALARM)
#define EV_WARM      (1u << 2)
#define EV_ACK       (1u << 3)

/* Created by CubeMX */
extern osThreadId_t sensorTaskHandle, alarmTaskHandle;
extern osMessageQueueId_t sampleQHandle, statusQHandle;
extern osMutexId_t uartMutexHandle;
extern osEventFlagsId_t appEventsHandle;
extern osTimerId_t warmupTimerHandle;
