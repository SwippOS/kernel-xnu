#ifndef SWIPP_THREAD_H
#define SWIPP_THREAD_H

#include "swipp/kernel.h"
#include "task.h"

typedef enum { THREAD_RUNNING, THREAD_WAITING, THREAD_TERMINATED } thread_state_t;

#define THREAD_PRIORITY_MIN 0
#define THREAD_PRIORITY_DEFAULT 16
#define THREAD_PRIORITY_MAX 31

typedef struct thread {
    uint32_t id;
    task_t *task;
    thread_state_t state;
    int priority;
    uint32_t wait_ticks;
    uint32_t quantum_ticks;
} thread_t;

kern_return_t thread_create(thread_t *thread, task_t *task, uint32_t id);
kern_return_t thread_create_with_priority(thread_t *thread, task_t *task,
                                          uint32_t id, int priority);

#endif
