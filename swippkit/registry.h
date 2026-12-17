#ifndef SWIPP_SWIPPKIT_REGISTRY_H
#define SWIPP_SWIPPKIT_REGISTRY_H

#include "swipp/kernel.h"

/*
 * SwippKit: the driver registry idea is borrowed from the XNU/IOKit split,
 * the implementation is original and deliberately tiny. A driver registers
 * a name and a probe callback; matching hardware arrives with the bus layer.
 */
#define SWIPPKIT_DRIVER_MAX 32u

typedef kern_return_t (*swippkit_probe_t)(void *context);

typedef struct {
    const char *name;
    swippkit_probe_t probe;
} swippkit_driver_t;

typedef struct {
    swippkit_driver_t drivers[SWIPPKIT_DRIVER_MAX];
    uint32_t count;
} swippkit_registry_t;

void swippkit_registry_init(swippkit_registry_t *registry);
kern_return_t swippkit_register(swippkit_registry_t *registry, const char *name,
                                swippkit_probe_t probe);
const swippkit_driver_t *swippkit_find(const swippkit_registry_t *registry,
                                       const char *name);

#endif
