// Data-ready ISR + sampling task: LIS3DSH -> xSampleQueue.

#include <FreeRTOS.h>
#include <queue.h>
#include <task.h>

#include "app.h"
#include "drivers/lis3dsh.h"
#include "hal/uart.h"
#include "stm32f4xx.h"
#include "tasks.h"

#define MAX_SYSCALL_PRIORITY_UNSHIFTED 5

// An accelerometer sample is ready - notify the sampling task.
void EXTI0_IRQHandler(void) {
  // Clear interrupt.
  EXTI->PR = EXTI_PR_PR0;

  BaseType_t xHigherPriorityTaskWoken = pdFALSE;
  vTaskNotifyGiveFromISR(xSamplingTaskHandle, &xHigherPriorityTaskWoken);
  portYIELD_FROM_ISR(xHigherPriorityTaskWoken);
}

uint32_t dropped_sample_count = 0;
uint32_t sample_notify_timeout_count = 0;
uint32_t sample_read_failure_count = 0;
void samplingTask(void *parameters) {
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
