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
#include "hal/uart.h"

/*-----------------------------------------------------------*/

static void blinkyTask(void *parameters) __attribute__((noreturn));
static void uartTask(void *parameters) __attribute__((noreturn));

/*-----------------------------------------------------------*/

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

  uart_puts("== Board initialized ==\r\n");

  static StaticTask_t blinkTaskTCB;
  static StackType_t blinkyTaskStack[configMINIMAL_STACK_SIZE];

  (void)xTaskCreateStatic(&blinkyTask, "blinky", configMINIMAL_STACK_SIZE, NULL,
                          4, &(blinkyTaskStack[0]), &(blinkTaskTCB));

  static StaticTask_t uartTaskTCB;
  static StackType_t uartTaskStack[configMINIMAL_STACK_SIZE];

  (void)xTaskCreateStatic(&uartTask, "uart", configMINIMAL_STACK_SIZE, NULL, 3,
                          &(uartTaskStack[0]), &(uartTaskTCB));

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
