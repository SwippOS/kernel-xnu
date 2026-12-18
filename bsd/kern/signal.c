#include "signal.h"

static int valid_signal(int n) { return n >= 1 && n <= SWIPP_SIGNAL_MAX; }

void signal_state_init(signal_state_t *state, process_t *process) {
    if (!state) return;
    state->process = process;
    state->pending_mask = 0;
    state->blocked_mask = 0;
}

kern_return_t signal_send(signal_state_t *state, int signal_number) {
    if (!state || !valid_signal(signal_number)) return KERN_INVALID_ARGUMENT;
    state->pending_mask |= 1u << (signal_number - 1);
    return KERN_SUCCESS;
}

kern_return_t signal_block(signal_state_t *state, int signal_number) {
    if (!state || !valid_signal(signal_number)) return KERN_INVALID_ARGUMENT;
    if (signal_number == SWIPP_SIGKILL) return KERN_INVALID_ARGUMENT;
    state->blocked_mask |= 1u << (signal_number - 1);
    return KERN_SUCCESS;
}

int signal_deliver_next(signal_state_t *state) {
    if (!state) return 0;
    /* SIGKILL is never blocked, everything else respects the mask. */
    uint32_t deliverable = state->pending_mask & ~state->blocked_mask;
    if (state->pending_mask & (1u << (SWIPP_SIGKILL - 1)))
        deliverable |= 1u << (SWIPP_SIGKILL - 1);
    for (int n = 1; n <= SWIPP_SIGNAL_MAX; n++) {
        if (deliverable & (1u << (n - 1))) {
            state->pending_mask &= ~(1u << (n - 1));
            return n;
        }
    }
    return 0;
}
