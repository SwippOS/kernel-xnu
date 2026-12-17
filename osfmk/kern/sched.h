#ifndef SWIPP_SCHED_H
#define SWIPP_SCHED_H

#include "thread.h"

/*
 * Wave scheduler (SwippOS custom policy): strict priority first, but a
 * waiting thread slowly rises like a wave through aging, so low priority
 * work cannot starve forever. Ties keep FIFO order.
 */
#define SCHED_QUEUE_MAX 64u
#define SCHED_AGING_STEP_TICKS 4u

typedef struct {
    thread_t *items[SCHED_QUEUE_MAX];
    uint32_t count;
    thread_t *current;
} sched_queue_t;

void sched_init(sched_queue_t *queue);
kern_return_t sched_enqueue(sched_queue_t *queue, thread_t *thread);
thread_t *sched_pick_next(sched_queue_t *queue);
void sched_tick(sched_queue_t *queue);
int sched_effective_priority(const thread_t *thread);

#endif
