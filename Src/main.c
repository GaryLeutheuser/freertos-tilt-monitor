/*
 * FreeRTOS Kernel V11.3.3
 * Copyright (C) 2021 Amazon.com, Inc. or its affiliates. All Rights Reserved.
 *
 * SPDX-License-Identifier: MIT
 *
 * Permission is hereby granted, free of charge, to any person obtaining a copy
 * of this software and associated documentation files (the "Software"), to deal
 * in the Software without restriction, including without limitation the rights
 * to use, copy, modify, merge, publish, distribute, sublicense, and/or sell
 * copies of the Software, and to permit persons to whom the Software is
 * furnished to do so, subject to the following conditions:
 *
 * The above copyright notice and this permission notice shall be included in
 * all copies or substantial portions of the Software.
 *
 * THE SOFTWARE IS PROVIDED "AS IS", WITHOUT WARRANTY OF ANY KIND, EXPRESS OR
 * IMPLIED, INCLUDING BUT NOT LIMITED TO THE WARRANTIES OF MERCHANTABILITY,
 * FITNESS FOR A PARTICULAR PURPOSE AND NONINFRINGEMENT. IN NO EVENT SHALL THE
 * AUTHORS OR COPYRIGHT HOLDERS BE LIABLE FOR ANY CLAIM, DAMAGES OR OTHER
 * LIABILITY, WHETHER IN AN ACTION OF CONTRACT, TORT OR OTHERWISE, ARISING FROM,
 * OUT OF OR IN CONNECTION WITH THE SOFTWARE OR THE USE OR OTHER DEALINGS IN THE
 * SOFTWARE.
 *
 * https://www.FreeRTOS.org
 * https://github.com/FreeRTOS
 *
 */

/*
 * This is a simple main that will start the FreeRTOS-Kernel and run a periodic
 * task that only delays if compiled with the template port, this project will
 * do nothing. For more information on getting started please look here:
 * https://www.freertos.org/Documentation/01-FreeRTOS-quick-start/01-Beginners-guide/02-Quick-start-guide
 */

/* FreeRTOS includes. */
#include <FreeRTOS.h>
#include <projdefs.h>
#include <queue.h>
#include <semphr.h>
#include <task.h>
#include <timers.h>

/* Standard includes. */
#include <stdio.h>

/* User includes. */
#include "board.h"
#include "drivers/lis3dsh.h"
#include "hal/spi.h"
#include "hal/uart.h"
#include "proc/tilt.h"
#include "stm32f4xx.h"

TaskHandle_t xBlinkyTaskHandle;
TaskHandle_t xSamplingTaskHandle;
TaskHandle_t xProcessingTaskHandle;
TaskHandle_t xDisplayTaskHandle;
#ifdef DEBUG
TaskHandle_t xStatsTaskHandle;
#endif

#define MAX_SYSCALL_PRIORITY_UNSHIFTED 5

#define TILT_WINDOW 10u

// Sample plus the tick it was taken on.
typedef struct {
  TickType_t tick;
  lis3dsh_sample_t accel;
} timed_sample_t;

// Tilt struct, so we can attach
// a tick for stale check.
typedef struct {
  TickType_t tick;
  float val;
} tilt_t;

#define SAMPLE_QUEUE_LENGTH 8
#define SAMPLE_QUEUE_ITEM_SIZE sizeof(timed_sample_t)
QueueHandle_t xSampleQueue;
uint8_t ucSampleQueueStorage[SAMPLE_QUEUE_LENGTH * SAMPLE_QUEUE_ITEM_SIZE];
StaticQueue_t xStaticQueue_Sample;

#define TILT_MAILBOX_ITEM_SIZE sizeof(tilt_t)
QueueHandle_t xTiltMailbox;
uint8_t ucTiltQueueStorage[1 * TILT_MAILBOX_ITEM_SIZE];
StaticQueue_t xStaticQueue_Tilt;

// An accelerometer sample is ready - notify the sampling task.
void EXTI0_IRQHandler(void) {
  // Clear interrupt.
  EXTI->PR = EXTI_PR_PR0;

  BaseType_t xHigherPriorityTaskWoken = pdFALSE;
  vTaskNotifyGiveFromISR(xSamplingTaskHandle, &xHigherPriorityTaskWoken);
  portYIELD_FROM_ISR(xHigherPriorityTaskWoken);
}

/*-----------------------------------------------------------*/

static void blinkyTask(void *parameters) __attribute__((noreturn));
static void samplingTask(void *parameters) __attribute__((noreturn));
static void processingTask(void *parameters) __attribute__((noreturn));
static void displayTask(void *parameters) __attribute__((noreturn));
#ifdef DEBUG
static void statsTask(void *parameters) __attribute__((noreturn));
#endif

/*-----------------------------------------------------------*/
uint32_t dropped_sample_count = 0;
uint32_t sample_notify_timeout_count = 0;
uint32_t sample_read_failure_count = 0;
static void samplingTask(void *parameters) {
  /* Unused parameters. */
  (void)parameters;

  // Initialize the accelerometer.
  lis3dsh_status_t err = lis3dsh_init();
  if (err != LIS3DSH_OK) {
    uart_puts("Error initializing the accelerometer.\r\n");

    // Maybe retry or reset or something later.
    while (1) {
    }
  }

  // Now that the accelerometer is ready to send this interrupt,
  // we are ready to receive it. It must be lower or equal priority
  // to MAX_SYSCALL, which is 5, since it calls xTaskNotifyGive
  // (a syscall) from the handler.
  NVIC_SetPriority(EXTI0_IRQn, MAX_SYSCALL_PRIORITY_UNSHIFTED);
  NVIC_ClearPendingIRQ(EXTI0_IRQn);
  NVIC_EnableIRQ(EXTI0_IRQn);

  for (;;) {
    // We expect a sample every 10 ms (100 Hz), so we'll wait up to 15 ms for
    // the next one.
    uint32_t val = ulTaskNotifyTake(pdTRUE, pdMS_TO_TICKS(15));
    if (val == 0) {
      // We timed out. Don't attempt to read.
      ++sample_notify_timeout_count;
      continue;
    }

    // Read the accel.
    timed_sample_t sample;
    sample.tick = xTaskGetTickCount();
    err = lis3dsh_read_xyz(&sample.accel);
    if (err != LIS3DSH_OK) {
      ++sample_read_failure_count;
      continue;
    }

    BaseType_t status = xQueueSend(xSampleQueue, &sample, 0);
    if (status != pdPASS) {
      ++dropped_sample_count;
    }
  }
}

// Sums TILT_WINDOW samples, then overwrites the tilt into the mailbox.
static void processingTask(void *parameters) {
  (void)parameters;

  uint8_t count = 0;
  int32_t y = 0;
  int32_t z = 0;
  for (;;) {
    timed_sample_t sample;
    BaseType_t status = xQueueReceive(xSampleQueue, &sample, pdMS_TO_TICKS(20));
    if (status == errQUEUE_EMPTY) {
      uart_puts("WARN: No samples for 20 ms!\r\n");
      continue;
    }

    // Processing then send to latest-value mailbox to display
    ++count;
    y += sample.accel.y;
    z += sample.accel.z;

    // Defensive; if we somehow get more than 10
    // averaged we'll still send it along and restart.
    if (count >= TILT_WINDOW) {
      tilt_t tilt;
      // Calculate tilt.
      tilt.val = tilt_deg(y, z);
      tilt.tick = sample.tick;

      // Write tilt into mailbox.
      xQueueOverwrite(xTiltMailbox, &tilt);

      count = 0;
      y = 0;
      z = 0;
    }
  }
}

static void displayTask(void *parameters) {
  (void)parameters;

  TickType_t xLastWakeTime = xTaskGetTickCount();

  for (;;) {
    // Read the latest tilt value and leave it in place so we always have a
    // value to read and use for display, even if updates are missing their
    // deadlines.
    tilt_t tilt;
    BaseType_t status = xQueuePeek(xTiltMailbox, &tilt, pdMS_TO_TICKS(100));
    if (status == errQUEUE_EMPTY) {
      uart_puts("WARN: No tilt yet!\r\n");
      continue;
    }

    if (xTaskGetTickCount() - tilt.tick > pdMS_TO_TICKS(1000)) {
      uart_puts("ERROR: Tilt data is more than a second old!.\r\n");
      continue;
    }

    uart_puts("Tilt: ");
    uart_put_fixed(tilt.val, 1);
    uart_puts(" deg\r\n");

    xTaskDelayUntil(&xLastWakeTime, pdMS_TO_TICKS(100));
  }
}

#ifdef DEBUG
// 6 tasks today (5 + idle), with some room to grow.
#define STATS_MAX_TASKS 8
#define STATS_PERIOD_MS 5000

// Prints each task's share of CPU time since boot, and how much of its stack
// it has never touched. Currently gets garbled by the accelerometer output but
// we'll mutex the UART soon.
static void statsTask(void *parameters) {
  (void)parameters;

  static TaskStatus_t status[STATS_MAX_TASKS];
  TickType_t xLastWakeTime = xTaskGetTickCount();

  for (;;) {
    (void)xTaskDelayUntil(&xLastWakeTime, pdMS_TO_TICKS(STATS_PERIOD_MS));

    configRUN_TIME_COUNTER_TYPE total = 0U;
    const UBaseType_t count =
        uxTaskGetSystemState(status, STATS_MAX_TASKS, &total);
    if (count == 0U) {
      uart_puts("stats: STATS_MAX_TASKS too small\r\n");
      continue;
    }
    if (total == 0U) {
      continue;
    }

    uart_puts("== task stats ==\r\n");
    for (UBaseType_t i = 0U; i < count; i++) {
      // Tenths of a percent, in 64 bits so it can't overflow.
      const uint32_t permille =
          (uint32_t)(((uint64_t)status[i].ulRunTimeCounter * 1000U) / total);
      uart_puts(status[i].pcTaskName);
      uart_puts(": ");
      uart_put_dec((int32_t)(permille / 10U));
      uart_puts(".");
      uart_put_dec((int32_t)(permille % 10U));
      uart_puts("% cpu | stack free: ");
      uart_put_dec((int32_t)status[i].usStackHighWaterMark);
      uart_puts(" words\r\n");
    }
  }
}
#endif

static void blinkyTask(void *parameters) {
  /* Unused parameters. */
  (void)parameters;

  TickType_t xLastWakeTime = xTaskGetTickCount();

  bool state = false;
  for (;;) {
    board_led_set(state);
    state = !state;
    // Doesn't matter if we were delayed for the heartbeat, don't use result.
    (void)xTaskDelayUntil(&xLastWakeTime,
                          pdMS_TO_TICKS(100)); /* delay 100 ticks */
  }
}

/*-----------------------------------------------------------*/

int main(void) {
  board_init();
  uart_init();
  spi1_init();

  uart_puts("== Board initialized ==\r\n");

  xSampleQueue = xQueueCreateStatic(SAMPLE_QUEUE_LENGTH, SAMPLE_QUEUE_ITEM_SIZE,
                                    ucSampleQueueStorage, &xStaticQueue_Sample);

  xTiltMailbox = xQueueCreateStatic(1, TILT_MAILBOX_ITEM_SIZE,
                                    ucTiltQueueStorage, &xStaticQueue_Tilt);

  static StaticTask_t blinkTaskTCB;
  static StackType_t blinkyTaskStack[configMINIMAL_STACK_SIZE];
  xBlinkyTaskHandle =
      xTaskCreateStatic(&blinkyTask, "blinky", configMINIMAL_STACK_SIZE, NULL,
                        2, &(blinkyTaskStack[0]), &(blinkTaskTCB));

  static StaticTask_t samplingTaskTCB;
  static StackType_t samplingTaskStack[configMINIMAL_STACK_SIZE];
  xSamplingTaskHandle =
      xTaskCreateStatic(&samplingTask, "sampling", configMINIMAL_STACK_SIZE,
                        NULL, 6, &(samplingTaskStack[0]), &(samplingTaskTCB));

  // TODO: priority.
  static StaticTask_t processingTaskTCB;
  static StackType_t processingTaskStack[configMINIMAL_STACK_SIZE];
  xProcessingTaskHandle = xTaskCreateStatic(
      &processingTask, "processing", configMINIMAL_STACK_SIZE, NULL, 5,
      &(processingTaskStack[0]), &(processingTaskTCB));

  static StaticTask_t displayTaskTCB;
  static StackType_t displayTaskStack[configMINIMAL_STACK_SIZE];
  xDisplayTaskHandle =
      xTaskCreateStatic(&displayTask, "display", configMINIMAL_STACK_SIZE, NULL,
                        4, &(displayTaskStack[0]), &(displayTaskTCB));

#ifdef DEBUG
  static StaticTask_t statsTaskTCB;
  static StackType_t statsTaskStack[configMINIMAL_STACK_SIZE];
  xStatsTaskHandle =
      xTaskCreateStatic(&statsTask, "stats", configMINIMAL_STACK_SIZE, NULL, 1,
                        &(statsTaskStack[0]), &(statsTaskTCB));
#endif

  // FreeRTOS requires that all priority bits be pre-emption priority bits.
  NVIC_SetPriorityGrouping(0);

  /* Start the scheduler. */
  vTaskStartScheduler();

  for (;;) {
    /* Should not reach here. */
  }

  return 0;
}
/*-----------------------------------------------------------*/

#if (configCHECK_FOR_STACK_OVERFLOW > 0)

void vApplicationStackOverflowHook(TaskHandle_t xTask, char *pcTaskName) {
  /* Check pcTaskName for the name of the offending task,
   * or pxCurrentTCB if pcTaskName has itself been corrupted. */
  (void)xTask;
  (void)pcTaskName;
  while (1) {
    // Get stuck here so we can inspect it ourselves for now.
  }
}

#endif /* #if ( configCHECK_FOR_STACK_OVERFLOW > 0 ) */
/*-----------------------------------------------------------*/
