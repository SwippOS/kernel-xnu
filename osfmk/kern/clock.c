#include "clock.h"

void clock_init(kernel_clock_t *clock) {
    if (!clock) return;
    clock->now_ticks = 0;
    clock->pending = 0;
    for (uint32_t i = 0; i < CLOCK_TIMER_MAX; i++) clock->timers[i].in_use = 0;
}

uint64_t clock_now(const kernel_clock_t *clock) {
    return clock ? clock->now_ticks : 0;
}

kern_return_t clock_timer_after(kernel_clock_t *clock, uint64_t delay_ticks,
                                clock_timer_fn fn, void *context) {
    if (!clock || !fn) return KERN_INVALID_ARGUMENT;
    for (uint32_t i = 0; i < CLOCK_TIMER_MAX; i++) {
        if (!clock->timers[i].in_use) {
            clock->timers[i] = (clock_timer_t){
                clock->now_ticks + delay_ticks, fn, context, 1};
            clock->pending++;
            return KERN_SUCCESS;
        }
    }
    return KERN_NO_SPACE;
}

uint32_t clock_advance(kernel_clock_t *clock, uint64_t ticks) {
    if (!clock) return 0;
    clock->now_ticks += ticks;
    uint32_t fired = 0;
    for (;;) {
        int best = -1;
        for (uint32_t i = 0; i < CLOCK_TIMER_MAX; i++) {
            const clock_timer_t *t = &clock->timers[i];
            if (!t->in_use || t->deadline > clock->now_ticks) continue;
            if (best < 0 || t->deadline < clock->timers[best].deadline)
                best = (int)i;
        }
        if (best < 0) break;
        clock_timer_t timer = clock->timers[best];
        clock->timers[best].in_use = 0;
        clock->pending--;
        fired++;
        timer.fn(timer.context);
    }
    return fired;
}
