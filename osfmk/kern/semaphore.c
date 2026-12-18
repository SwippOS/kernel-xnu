#include "semaphore.h"

void semaphore_init(semaphore_t *sem, int32_t initial) {
    if (!sem) return;
    sem->value = initial < 0 ? 0 : initial;
    sem->waiters = 0;
}

kern_return_t semaphore_wait(semaphore_t *sem) {
    if (!sem) return KERN_INVALID_ARGUMENT;
    if (sem->value > 0) {
        sem->value--;
        return KERN_SUCCESS;
    }
    sem->waiters++;
    return KERN_WOULD_BLOCK;
}

kern_return_t semaphore_try_wait(semaphore_t *sem) {
    if (!sem) return KERN_INVALID_ARGUMENT;
    if (sem->value <= 0) return KERN_WOULD_BLOCK;
    sem->value--;
    return KERN_SUCCESS;
}

kern_return_t semaphore_signal(semaphore_t *sem) {
    if (!sem) return KERN_INVALID_ARGUMENT;
    if (sem->waiters > 0) {
        sem->waiters--;
        return KERN_SUCCESS;
    }
    sem->value++;
    return KERN_SUCCESS;
}
