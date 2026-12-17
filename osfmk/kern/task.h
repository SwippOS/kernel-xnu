#ifndef SWIPP_TASK_H
#define SWIPP_TASK_H

#include "swipp/kernel.h"

typedef struct task {
    uint32_t id;
    uint32_t thread_count;
    int active;
} task_t;

kern_return_t task_create(task_t *task, uint32_t id);
kern_return_t task_terminate(task_t *task);

#endif
