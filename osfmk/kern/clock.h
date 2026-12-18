#ifndef SWIPP_CLOCK_H
#define SWIPP_CLOCK_H

#include "swipp/kernel.h"

/*
 * Mach-like clock service (concept borrowed from XNU, code original):
 * one monotonic tick counter plus a small deadline-ordered timer queue.
 * Timers fire from clock_advance(), never from interrupt context here.
 */
#define CLOCK_TIMER_MAX 32u

typedef void (*clock_timer_fn)(void *context);

typedef struct {
    uint64_t deadline;
    clock_timer_fn fn;
    void *context;
    int in_use;
} clock_timer_t;

typedef struct {
    uint64_t now_ticks;
    clock_timer_t timers[CLOCK_TIMER_MAX];
    uint32_t pending;
} kernel_clock_t;

void clock_init(kernel_clock_t *clock);
uint64_t clock_now(const kernel_clock_t *clock);
kern_return_t clock_timer_after(kernel_clock_t *clock, uint64_t delay_ticks,
                                clock_timer_fn fn, void *context);
uint32_t clock_advance(kernel_clock_t *clock, uint64_t ticks);

#endif
