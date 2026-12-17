#include "thread.h"

kern_return_t thread_create_with_priority(thread_t *thread, task_t *task,
                                          uint32_t id, int priority) {
    if (thread == NULL || task == NULL || !task->active || id == 0)
        return KERN_INVALID_ARGUMENT;
    if (priority < THREAD_PRIORITY_MIN || priority > THREAD_PRIORITY_MAX)
        return KERN_INVALID_ARGUMENT;
    thread->id = id;
    thread->task = task;
    thread->state = THREAD_WAITING;
    thread->priority = priority;
    thread->wait_ticks = 0;
    thread->quantum_ticks = 4;
    task->thread_count++;
    return KERN_SUCCESS;
}

kern_return_t thread_create(thread_t *thread, task_t *task, uint32_t id) {
    return thread_create_with_priority(thread, task, id, THREAD_PRIORITY_DEFAULT);
}
