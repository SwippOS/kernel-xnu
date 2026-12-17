#include "process.h"

kern_return_t process_init(process_t *proc, int pid, int ppid) {
    if (proc == NULL || pid <= 0) return KERN_INVALID_ARGUMENT;
    proc->pid = pid;
    proc->ppid = ppid;
    return KERN_SUCCESS;
}
