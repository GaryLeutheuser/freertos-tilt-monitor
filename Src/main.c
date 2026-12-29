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
#include "stm32f4xx.h"

TaskHandle_t xBlinkyTaskHandle;
TaskHandle_t xUartTaskHandle;
TaskHandle_t xSamplingTaskHandle;
TaskHandle_t xConsumerTaskHandle;
#ifdef DEBUG
TaskHandle_t xStatsTaskHandle;
#endif

#define MAX_SYSCALL_PRIORITY_UNSHIFTED 5

// Sample plus the tick it was taken on.
typedef struct {
  TickType_t tick;
  lis3dsh_sample_t accel;
} timed_sample_t;

#define SAMPLE_QUEUE_LENGTH 256
#define SAMPLE_QUEUE_ITEM_SIZE sizeof(timed_sample_t)
QueueHandle_t xSampleQueue;
uint8_t ucSampleQueueStorage[SAMPLE_QUEUE_LENGTH * SAMPLE_QUEUE_ITEM_SIZE];
StaticQueue_t xStaticQueue_Sample;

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
static void uartTask(void *parameters) __attribute__((noreturn));
static void samplingTask(void *parameters) __attribute__((noreturn));
static void consumerTask(void *parameters) __attribute__((noreturn));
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

static void consumerTask(void *parameters) {
  (void)parameters;

  for (;;) {
    timed_sample_t sample;
    BaseType_t status = xQueueReceive(xSampleQueue, &sample, pdMS_TO_TICKS(20));
    if (status == errQUEUE_EMPTY) {
      uart_puts("WARN: No data in sample queue for 20 ms!\r\n");
      continue;
    }

    // ms since scheduler start (int32_t wraps after ~24 days, fine for now)
    uart_puts("T: ");
    uart_put_dec((int32_t)(sample.tick * portTICK_PERIOD_MS));
    uart_puts(" ms | X: ");
    uart_put_dec((int32_t)sample.accel.x * LIS3DSH_UG_PER_COUNT / 1000);
    uart_puts(" mg | Y: ");
    uart_put_dec((int32_t)sample.accel.y * LIS3DSH_UG_PER_COUNT / 1000);
    uart_puts(" | Z: ");
    uart_put_dec((int32_t)sample.accel.z * LIS3DSH_UG_PER_COUNT / 1000);
    uart_puts("\r\n");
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
    // Doesn't matter if we were delayed for this demo app, don't use result.
    (void)xTaskDelayUntil(&xLastWakeTime,
                          pdMS_TO_TICKS(100)); /* delay 100 ticks */
  }
}

static void uartTask(void *parameters) {
  (void)parameters;

  TickType_t xLastWakeTime = xTaskGetTickCount();

  uint32_t sequence = 0UL;
  for (;;) {
    uart_puts("Hello, world! | ");
    uart_put_hex32(sequence++);
    uart_puts("\r\n");
    // Doesn't matter if we were delayed for this demo app, don't use result.
    xTaskDelayUntil(&xLastWakeTime, pdMS_TO_TICKS(1000));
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

  static StaticTask_t blinkTaskTCB;
  static StackType_t blinkyTaskStack[configMINIMAL_STACK_SIZE];
  xBlinkyTaskHandle =
      xTaskCreateStatic(&blinkyTask, "blinky", configMINIMAL_STACK_SIZE, NULL,
                        1, &(blinkyTaskStack[0]), &(blinkTaskTCB));

  static StaticTask_t uartTaskTCB;
  static StackType_t uartTaskStack[configMINIMAL_STACK_SIZE];
  xUartTaskHandle =
      xTaskCreateStatic(&uartTask, "uart", configMINIMAL_STACK_SIZE, NULL, 2,
                        &(uartTaskStack[0]), &(uartTaskTCB));

  static StaticTask_t samplingTaskTCB;
  static StackType_t samplingTaskStack[configMINIMAL_STACK_SIZE];
  xSamplingTaskHandle =
      xTaskCreateStatic(&samplingTask, "sampling", configMINIMAL_STACK_SIZE,
                        NULL, 4, &(samplingTaskStack[0]), &(samplingTaskTCB));

  static StaticTask_t consumerTaskTCB;
  static StackType_t consumerTaskStack[configMINIMAL_STACK_SIZE];
  xConsumerTaskHandle =
      xTaskCreateStatic(&consumerTask, "consumer", configMINIMAL_STACK_SIZE,
                        NULL, 3, &(consumerTaskStack[0]), &(consumerTaskTCB));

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
