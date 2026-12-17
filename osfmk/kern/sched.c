#include "sched.h"

void sched_init(sched_queue_t *queue) {
    if (queue == NULL) return;
    queue->count = 0;
    queue->current = NULL;
    for (uint32_t i = 0; i < SCHED_QUEUE_MAX; i++) queue->items[i] = NULL;
}

int sched_effective_priority(const thread_t *thread) {
    if (thread == NULL) return THREAD_PRIORITY_MIN;
    int aged = thread->priority + (int)(thread->wait_ticks / SCHED_AGING_STEP_TICKS);
    return aged > THREAD_PRIORITY_MAX ? THREAD_PRIORITY_MAX : aged;
}

kern_return_t sched_enqueue(sched_queue_t *queue, thread_t *thread) {
    if (queue == NULL || thread == NULL) return KERN_INVALID_ARGUMENT;
    if (queue->count >= SCHED_QUEUE_MAX) return KERN_NO_SPACE;
    thread->state = THREAD_WAITING;
    queue->items[queue->count++] = thread;
    return KERN_SUCCESS;
}

thread_t *sched_pick_next(sched_queue_t *queue) {
    if (queue == NULL || queue->count == 0) return NULL;
    uint32_t best = 0;
    for (uint32_t i = 1; i < queue->count; i++) {
        if (sched_effective_priority(queue->items[i]) >
            sched_effective_priority(queue->items[best]))
            best = i;
    }
    thread_t *picked = queue->items[best];
    for (uint32_t i = best + 1; i < queue->count; i++)
        queue->items[i - 1] = queue->items[i];
    queue->count--;
    picked->state = THREAD_RUNNING;
    picked->wait_ticks = 0;
    queue->current = picked;
    return picked;
}

void sched_tick(sched_queue_t *queue) {
    if (queue == NULL) return;
    for (uint32_t i = 0; i < queue->count; i++) queue->items[i]->wait_ticks++;
}
