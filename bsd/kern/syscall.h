#ifndef SWIPP_SYSCALL_H
#define SWIPP_SYSCALL_H

#include "swipp/kernel.h"
#include "process.h"

/* BSD-like syscall numbers. SwippOS numbering, not Darwin numbering. */
#define SYS_SWIPP_EXIT 1
#define SYS_SWIPP_GETPID 2
#define SYS_SWIPP_WRITE 3
#define SYS_SWIPP_YIELD 4

typedef struct {
    process_t *process;
    uint64_t result;
} syscall_context_t;

kern_return_t syscall_dispatch(syscall_context_t *context, uint32_t number,
                               uint64_t arg0, uint64_t arg1);

#endif
