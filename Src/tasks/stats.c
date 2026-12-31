// DEBUG only: run-time stats and stack high-water marks over UART.

#include <FreeRTOS.h>
#include <queue.h>
#include <task.h>

#include "app.h"
#include "hal/uart.h"
#include "tasks.h"

#ifdef DEBUG
// 6 tasks today (5 + idle), with some room to grow.
#define STATS_MAX_TASKS 8
#define STATS_PERIOD_MS 5000

// Prints each task's share of CPU time since boot, and how much of its stack
// it has never touched. Currently gets garbled by the accelerometer output but
// we'll mutex the UART soon.
void statsTask(void *parameters) {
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
