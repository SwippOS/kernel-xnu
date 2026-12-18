#include "host_if.h"

static int memory_is_sane(const swipp_host_memory_t *memory) {
    if (memory->size == 0) return 0;
    if (memory->base % SWIPP_PAGE_SIZE != 0) return 0;
    if (memory->size % SWIPP_PAGE_SIZE != 0) return 0;
    /* The carve-out must not wrap around the address space. */
    if (memory->base + memory->size < memory->base) return 0;
    return 1;
}

kern_return_t swipp_host_if_validate(const swipp_host_if_t *host) {
    if (host == NULL) return KERN_INVALID_ARGUMENT;
    if (host->capabilities & ~SWIPP_HOST_CAP_ALL) return KERN_INVALID_ARGUMENT;
    if (host->cpu_count == 0) return KERN_INVALID_ARGUMENT;
    if ((host->capabilities & SWIPP_HOST_CAP_MEMORY) &&
        !memory_is_sane(&host->memory)) {
        return KERN_INVALID_ARGUMENT;
    }
    if ((host->capabilities & SWIPP_HOST_CAP_TIMER) &&
        host->arm_timer == NULL) {
        return KERN_INVALID_ARGUMENT;
    }
    if ((host->capabilities & SWIPP_HOST_CAP_IPI) && host->send_ipi == NULL) {
        return KERN_INVALID_ARGUMENT;
    }
    if ((host->capabilities & SWIPP_HOST_CAP_CONSOLE) &&
        host->write_console == NULL) {
        return KERN_INVALID_ARGUMENT;
    }
    return KERN_SUCCESS;
}

int swipp_host_if_has(const swipp_host_if_t *host, uint32_t capability) {
    if (host == NULL) return 0;
    return (host->capabilities & capability) == capability;
}

kern_return_t swipp_host_arm_timer(const swipp_host_if_t *host,
                                   uint64_t deadline_ticks) {
    if (!swipp_host_if_has(host, SWIPP_HOST_CAP_TIMER) ||
        host->arm_timer == NULL) {
        return KERN_NOT_FOUND;
    }
    return host->arm_timer(host->context, deadline_ticks);
}

kern_return_t swipp_host_send_ipi(const swipp_host_if_t *host, uint32_t cpu) {
    if (!swipp_host_if_has(host, SWIPP_HOST_CAP_IPI) ||
        host->send_ipi == NULL) {
        return KERN_NOT_FOUND;
    }
    if (cpu >= host->cpu_count) return KERN_INVALID_ARGUMENT;
    return host->send_ipi(host->context, cpu);
}

kern_return_t swipp_host_write_console(const swipp_host_if_t *host,
                                       const uint8_t *bytes, size_t length) {
    if (bytes == NULL && length != 0) return KERN_INVALID_ARGUMENT;
    if (!swipp_host_if_has(host, SWIPP_HOST_CAP_CONSOLE) ||
        host->write_console == NULL) {
        return KERN_NOT_FOUND;
    }
    return host->write_console(host->context, bytes, length);
}

kern_return_t swipp_host_deliver_fault(const swipp_host_if_t *host,
                                       const swipp_host_fault_t *fault) {
    if (host == NULL || fault == NULL) return KERN_INVALID_ARGUMENT;
    if (!swipp_host_if_has(host, SWIPP_HOST_CAP_FAULTS)) return KERN_NOT_FOUND;
    if (host->on_fault == NULL) return KERN_NOT_FOUND;
    if (fault->cpu >= host->cpu_count) return KERN_INVALID_ARGUMENT;
    if (fault->kind < SWIPP_HOST_FAULT_PAGE ||
        fault->kind > SWIPP_HOST_FAULT_IPI) {
        return KERN_INVALID_ARGUMENT;
    }
    return host->on_fault(host->context, fault);
}
