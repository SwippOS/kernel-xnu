#ifndef SWIPP_SEMAPHORE_H
#define SWIPP_SEMAPHORE_H

#include "swipp/kernel.h"

/*
 * Mach-like counting semaphore (concept borrowed from XNU, code
 * original). There is no blocking yet, so a wait that cannot proceed
 * reports KERN_WOULD_BLOCK and is remembered as a waiter; signal()
 * hands the token straight to the oldest waiter count first.
 */
typedef struct {
    int32_t value;
    uint32_t waiters;
} semaphore_t;

void semaphore_init(semaphore_t *sem, int32_t initial);
kern_return_t semaphore_wait(semaphore_t *sem);
kern_return_t semaphore_signal(semaphore_t *sem);
kern_return_t semaphore_try_wait(semaphore_t *sem);

#endif
