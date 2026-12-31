#ifndef ACCEL_TASKS_H
#define ACCEL_TASKS_H

// Task entry points, one per file in Src/tasks/.

void samplingTask(void *parameters) __attribute__((noreturn));
void processingTask(void *parameters) __attribute__((noreturn));
void serialOutputTask(void *parameters) __attribute__((noreturn));
void ledOutputTask(void *parameters) __attribute__((noreturn));
#ifdef DEBUG
void statsTask(void *parameters) __attribute__((noreturn));
#endif

#endif
