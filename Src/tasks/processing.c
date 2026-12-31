// Processing task: xSampleQueue -> tilt -> xTiltMailbox.

#include <FreeRTOS.h>
#include <queue.h>
#include <task.h>

#include "app.h"
#include "calc/tilt.h"
#include "hal/uart.h"
#include "tasks.h"

#define TILT_WINDOW 10u

// Sums TILT_WINDOW samples, then overwrites the tilt into the mailbox.
void processingTask(void *parameters) {
  (void)parameters;

  uint8_t count = 0;
  int32_t x = 0;
  int32_t y = 0;
  int32_t z = 0;
  for (;;) {
    timed_sample_t sample;
    BaseType_t status = xQueueReceive(xSampleQueue, &sample, pdMS_TO_TICKS(20));
    if (status == errQUEUE_EMPTY) {
      uart_puts("WARN: No samples for 20 ms!\r\n");
      continue;
    }

    // Processing then send to latest-value mailbox for the output tasks
    ++count;
    x += sample.accel.x;
    y += sample.accel.y;
    z += sample.accel.z;

    // Defensive; if we somehow get more than 10
    // averaged we'll still send it along and restart.
    if (count >= TILT_WINDOW) {
      tilt_t tilt;
      // Calculate tilt.
      tilt.roll = tilt_roll_deg(y, z);
      tilt.pitch = tilt_pitch_deg(x, y, z);
      tilt.tick = sample.tick;

      // Write tilt into mailbox.
      xQueueOverwrite(xTiltMailbox, &tilt);

      count = 0;
      x = 0;
      y = 0;
      z = 0;
    }
  }
}
