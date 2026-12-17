#include "task.h"

kern_return_t task_create(task_t *task, uint32_t id) {
    if (task == NULL || id == 0) return KERN_INVALID_ARGUMENT;
    task->id = id;
    task->thread_count = 0;
    task->active = 1;
    return KERN_SUCCESS;
}

kern_return_t task_terminate(task_t *task) {
    if (task == NULL) return KERN_INVALID_ARGUMENT;
    task->active = 0;
    task->thread_count = 0;
    return KERN_SUCCESS;
}
