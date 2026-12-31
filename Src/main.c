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
#include <queue.h>
#include <task.h>

/* User includes. */
#include "app.h"
#include "board.h"
#include "hal/spi.h"
#include "hal/uart.h"
#include "stm32f4xx.h"
#include "tasks.h"

TaskHandle_t xLedOutputTaskHandle;
TaskHandle_t xSamplingTaskHandle;
TaskHandle_t xProcessingTaskHandle;
TaskHandle_t xSerialOutputTaskHandle;
#ifdef DEBUG
TaskHandle_t xStatsTaskHandle;
#endif

#define SAMPLE_QUEUE_LENGTH 8
#define SAMPLE_QUEUE_ITEM_SIZE sizeof(timed_sample_t)
QueueHandle_t xSampleQueue;
static uint8_t
    ucSampleQueueStorage[SAMPLE_QUEUE_LENGTH * SAMPLE_QUEUE_ITEM_SIZE];
static StaticQueue_t xStaticQueue_Sample;

#define TILT_MAILBOX_ITEM_SIZE sizeof(tilt_t)
QueueHandle_t xTiltMailbox;
static uint8_t ucTiltQueueStorage[1 * TILT_MAILBOX_ITEM_SIZE];
static StaticQueue_t xStaticQueue_Tilt;

// Task priorities, high to low. 0 is idle, configMAX_PRIORITIES is 10.
#define SAMPLING_TASK_PRIORITY 6
#define PROCESSING_TASK_PRIORITY 5
#define LED_OUTPUT_TASK_PRIORITY 4    // LED is primary form of output
#define SERIAL_OUTPUT_TASK_PRIORITY 3 // Serial is secondary
#define STATS_TASK_PRIORITY 1
// Implicit IDLE is at 0

// tasks.c configASSERTs this at task create; catch it at build instead.
_Static_assert(SAMPLING_TASK_PRIORITY < configMAX_PRIORITIES,
               "highest task priority must be < configMAX_PRIORITIES");

/*-----------------------------------------------------------*/

int main(void) {
  board_init();
  uart_init();
  spi1_init();
  board_leds_pwm_init();

  uart_puts("== Board initialized ==\r\n");

  xSampleQueue = xQueueCreateStatic(SAMPLE_QUEUE_LENGTH, SAMPLE_QUEUE_ITEM_SIZE,
                                    ucSampleQueueStorage, &xStaticQueue_Sample);

  xTiltMailbox = xQueueCreateStatic(1, TILT_MAILBOX_ITEM_SIZE,
                                    ucTiltQueueStorage, &xStaticQueue_Tilt);

  static StaticTask_t ledOutputTaskTCB;
  static StackType_t ledOutputTaskStack[configMINIMAL_STACK_SIZE];
  xLedOutputTaskHandle = xTaskCreateStatic(
      &ledOutputTask, "ledOutput", configMINIMAL_STACK_SIZE, NULL,
      LED_OUTPUT_TASK_PRIORITY, &(ledOutputTaskStack[0]), &(ledOutputTaskTCB));

  static StaticTask_t samplingTaskTCB;
  static StackType_t samplingTaskStack[configMINIMAL_STACK_SIZE];
  xSamplingTaskHandle = xTaskCreateStatic(
      &samplingTask, "sampling", configMINIMAL_STACK_SIZE, NULL,
      SAMPLING_TASK_PRIORITY, &(samplingTaskStack[0]), &(samplingTaskTCB));

  static StaticTask_t processingTaskTCB;
  static StackType_t processingTaskStack[configMINIMAL_STACK_SIZE];
  xProcessingTaskHandle =
      xTaskCreateStatic(&processingTask, "processing", configMINIMAL_STACK_SIZE,
                        NULL, PROCESSING_TASK_PRIORITY,
                        &(processingTaskStack[0]), &(processingTaskTCB));

  static StaticTask_t serialOutputTaskTCB;
  static StackType_t serialOutputTaskStack[configMINIMAL_STACK_SIZE];
  xSerialOutputTaskHandle = xTaskCreateStatic(
      &serialOutputTask, "serialOutput", configMINIMAL_STACK_SIZE, NULL,
      SERIAL_OUTPUT_TASK_PRIORITY, &(serialOutputTaskStack[0]),
      &(serialOutputTaskTCB));

#ifdef DEBUG
  static StaticTask_t statsTaskTCB;
  static StackType_t statsTaskStack[configMINIMAL_STACK_SIZE];
  xStatsTaskHandle = xTaskCreateStatic(
      &statsTask, "stats", configMINIMAL_STACK_SIZE, NULL, STATS_TASK_PRIORITY,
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
