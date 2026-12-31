#ifndef ACCEL_APP_H
#define ACCEL_APP_H

// Shared between tasks. Everything here is defined and created in main.c.

#include <FreeRTOS.h>
#include <queue.h>
#include <task.h>

#include "drivers/lis3dsh.h"

// Sample plus the tick it was taken on.
typedef struct {
  TickType_t tick;
  lis3dsh_sample_t accel;
} timed_sample_t;

// Tilt struct, so we can attach
// a tick for stale check.
typedef struct {
  TickType_t tick;
  float roll;
  float pitch;
} tilt_t;

// sampling -> processing
extern QueueHandle_t xSampleQueue;
// processing -> output tasks, latest value only (overwrite/peek)
extern QueueHandle_t xTiltMailbox;

extern TaskHandle_t xLedOutputTaskHandle;
extern TaskHandle_t xSamplingTaskHandle;
extern TaskHandle_t xProcessingTaskHandle;
extern TaskHandle_t xSerialOutputTaskHandle;
#ifdef DEBUG
extern TaskHandle_t xStatsTaskHandle;
#endif

#endif
