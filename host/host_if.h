#ifndef SWIPP_HOST_IF_H
#define SWIPP_HOST_IF_H

#include "swipp/kernel.h"

/*
 * Swipp Host Interface (SHI): an original, narrow boundary between the
 * SwippOS kernel and whatever machine or host kernel lends it resources.
 * The general idea -- keep the hosted kernel behind one small, explicit
 * service interface -- is a common hosted-kernel pattern. This API, its
 * names and its implementation are SwippOS work; no third-party kernel
 * code or headers are used here.
 *
 * A host advertises capabilities and supplies callbacks only for the
 * services it really provides. The kernel must ask through this table
 * instead of reaching into host internals, which keeps the two sides
 * independently replaceable (bare metal, installer, or a host kernel).
 */
#define SWIPP_HOST_CAP_MEMORY   (1u << 0) /* a reserved memory carve-out */
#define SWIPP_HOST_CAP_TIMER    (1u << 1) /* arm a one-shot deadline */
#define SWIPP_HOST_CAP_IPI      (1u << 2) /* wake another hosted CPU */
#define SWIPP_HOST_CAP_FAULTS   (1u << 3) /* faults are forwarded to us */
#define SWIPP_HOST_CAP_CONSOLE  (1u << 4) /* byte console for early log */
#define SWIPP_HOST_CAP_CHANNELS (1u << 5) /* byte channels to the host */
#define SWIPP_HOST_CAP_SHARED   (1u << 6) /* shared-memory windows */
#define SWIPP_HOST_CAP_ALL      0x7fu

typedef struct {
    uint64_t base; /* first physical address of the carve-out */
    uint64_t size; /* bytes; must be a whole number of pages */
} swipp_host_memory_t;

typedef enum {
    SWIPP_HOST_FAULT_PAGE = 1,
    SWIPP_HOST_FAULT_USER_EXCEPTION = 2,
    SWIPP_HOST_FAULT_TIMER = 3,
    SWIPP_HOST_FAULT_IPI = 4
} swipp_host_fault_kind_t;

typedef struct {
    swipp_host_fault_kind_t kind;
    uint32_t cpu;      /* hosted CPU the event belongs to */
    uint64_t address;  /* faulting address, when the kind has one */
    uint64_t detail;   /* host-defined detail, opaque to the kernel */
} swipp_host_fault_t;

typedef kern_return_t (*swipp_host_timer_fn)(void *context,
                                             uint64_t deadline_ticks);
typedef kern_return_t (*swipp_host_ipi_fn)(void *context, uint32_t cpu);
typedef kern_return_t (*swipp_host_console_fn)(void *context,
                                               const uint8_t *bytes,
                                               size_t length);
typedef kern_return_t (*swipp_host_fault_fn)(void *context,
                                             const swipp_host_fault_t *fault);

typedef struct {
    uint32_t capabilities;
    uint32_t cpu_count;
    swipp_host_memory_t memory;
    void *context;
    swipp_host_timer_fn arm_timer;
    swipp_host_ipi_fn send_ipi;
    swipp_host_console_fn write_console;
    swipp_host_fault_fn on_fault; /* kernel side, registered by SwippOS */
} swipp_host_if_t;

/*
 * Validate a host description before the kernel trusts it: known
 * capability bits only, at least one CPU, a page-aligned non-empty
 * carve-out when memory is advertised, and a callback present for every
 * advertised callable service.
 */
kern_return_t swipp_host_if_validate(const swipp_host_if_t *host);
int swipp_host_if_has(const swipp_host_if_t *host, uint32_t capability);

/* Service requests; each fails cleanly when the host lacks the service. */
kern_return_t swipp_host_arm_timer(const swipp_host_if_t *host,
                                   uint64_t deadline_ticks);
kern_return_t swipp_host_send_ipi(const swipp_host_if_t *host, uint32_t cpu);
kern_return_t swipp_host_write_console(const swipp_host_if_t *host,
                                       const uint8_t *bytes, size_t length);

/*
 * Deliver one forwarded fault or exception to the kernel handler.
 * The host keeps its own exception vectors and hands the event over;
 * the kernel decides what it means.
 */
kern_return_t swipp_host_deliver_fault(const swipp_host_if_t *host,
                                       const swipp_host_fault_t *fault);

#endif
