#ifndef SWIPP_SIGNAL_H
#define SWIPP_SIGNAL_H

#include "swipp/kernel.h"
#include "process.h"

/*
 * BSD-like signals (concept borrowed from XNU, code original) with
 * SwippOS numbering: a pending mask per process, delivery clears the
 * lowest pending signal first. Handlers arrive with userland.
 */
#define SWIPP_SIGINT 2
#define SWIPP_SIGKILL 9
#define SWIPP_SIGTERM 15
#define SWIPP_SIGCHLD 20
#define SWIPP_SIGNAL_MAX 31

typedef struct {
    process_t *process;
    uint32_t pending_mask;
    uint32_t blocked_mask;
} signal_state_t;

void signal_state_init(signal_state_t *state, process_t *process);
kern_return_t signal_send(signal_state_t *state, int signal_number);
kern_return_t signal_block(signal_state_t *state, int signal_number);
int signal_deliver_next(signal_state_t *state);

#endif
