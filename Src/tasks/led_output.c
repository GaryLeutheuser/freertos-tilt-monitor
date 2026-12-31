// LED output task.

#include <FreeRTOS.h>
#include <task.h>

#include "app.h"
#include "board.h"
#include "calc/level.h"
#include "tasks.h"

#define MAX_DEG 15

void ledOutputTask(void *parameters) {
  /* Unused parameters. */
  (void)parameters;

  TickType_t xLastWakeTime = xTaskGetTickCount();

  for (;;) {
    xTaskDelayUntil(&xLastWakeTime, pdMS_TO_TICKS(100));

    tilt_t tilt;
    BaseType_t status = xQueuePeek(xTiltMailbox, &tilt, 0);
    if (status == errQUEUE_EMPTY) {
      // Just don't output anything.
      continue;
    }

    if (xTaskGetTickCount() - tilt.tick > pdMS_TO_TICKS(1000)) {
      // All on to indicate error.
      board_led_duty(BOARD_LED_BLUE, BOARD_LED_DUTY_MAX);
      board_led_duty(BOARD_LED_ORANGE, BOARD_LED_DUTY_MAX);
      board_led_duty(BOARD_LED_RED, BOARD_LED_DUTY_MAX);
      board_led_duty(BOARD_LED_GREEN, BOARD_LED_DUTY_MAX);
      continue;
    }

    // Compute duty cycles for pitch and roll LEDs.
    // We'll do this orientation:
    // BLUE -roll
    // ORANGE +roll
    // RED -pitch
    // GREEN +pitch

    uint16_t neg_roll_duty =
        level_duty(-tilt.roll, MAX_DEG, BOARD_LED_DUTY_MAX);
    board_led_duty(BOARD_LED_BLUE, neg_roll_duty);

    uint16_t pos_roll_duty = level_duty(tilt.roll, MAX_DEG, BOARD_LED_DUTY_MAX);
    board_led_duty(BOARD_LED_ORANGE, pos_roll_duty);

    uint16_t neg_pitch_duty =
        level_duty(-tilt.pitch, MAX_DEG, BOARD_LED_DUTY_MAX);
    board_led_duty(BOARD_LED_RED, neg_pitch_duty);

    uint16_t pos_pitch_duty =
        level_duty(tilt.pitch, MAX_DEG, BOARD_LED_DUTY_MAX);
    board_led_duty(BOARD_LED_GREEN, pos_pitch_duty);

    // TODO: Blink in pattern to indicate level?
  }
}
