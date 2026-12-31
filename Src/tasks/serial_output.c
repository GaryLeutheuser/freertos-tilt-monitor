// Serial output task: xTiltMailbox -> UART at 10 Hz.

#include <FreeRTOS.h>
#include <queue.h>
#include <task.h>

#include "app.h"
#include "hal/uart.h"
#include "tasks.h"

void serialOutputTask(void *parameters) {
  (void)parameters;

  TickType_t xLastWakeTime = xTaskGetTickCount();

  for (;;) {
    xTaskDelayUntil(&xLastWakeTime, pdMS_TO_TICKS(100));

    // Read the latest tilt value and leave it in place so we always have a
    // value to read and use for display, even if updates are missing their
    // deadlines.
    tilt_t tilt;
    BaseType_t status = xQueuePeek(xTiltMailbox, &tilt, 0);
    if (status == errQUEUE_EMPTY) {
      uart_puts("WARN: No tilt yet!\r\n");
      continue;
    }

    if (xTaskGetTickCount() - tilt.tick > pdMS_TO_TICKS(1000)) {
      uart_puts("ERROR: Tilt data is more than a second old!.\r\n");
      continue;
    }

    uart_puts("Roll: ");
    uart_put_fixed(tilt.roll, 1);
    uart_puts(", Pitch: ");
    uart_put_fixed(tilt.pitch, 1);
    uart_puts("\r\n");
  }
}
