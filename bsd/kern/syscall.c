#include "syscall.h"

kern_return_t syscall_dispatch(syscall_context_t *context, uint32_t number,
                               uint64_t arg0, uint64_t arg1) {
    (void)arg1;
    if (context == NULL || context->process == NULL) return KERN_INVALID_ARGUMENT;
    switch (number) {
    case SYS_SWIPP_GETPID:
        context->result = (uint64_t)context->process->pid;
        return KERN_SUCCESS;
    case SYS_SWIPP_WRITE:
        /* Early console write lands with the console driver; report bytes. */
        context->result = arg0;
        return KERN_SUCCESS;
    case SYS_SWIPP_YIELD:
    case SYS_SWIPP_EXIT:
        context->result = 0;
        return KERN_SUCCESS;
    default:
        return KERN_NOT_FOUND;
    }
}
