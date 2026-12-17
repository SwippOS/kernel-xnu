#ifndef SWIPP_PROCESS_H
#define SWIPP_PROCESS_H

#include "swipp/kernel.h"

typedef struct {
    int pid;
    int ppid;
} process_t;

kern_return_t process_init(process_t *proc, int pid, int ppid);

#endif
