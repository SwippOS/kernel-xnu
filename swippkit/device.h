#ifndef SWIPP_SWIPPKIT_DEVICE_H
#define SWIPP_SWIPPKIT_DEVICE_H

#include "swipp/kernel.h"
#include "registry.h"

/*
 * SwippKit device matching (the IOKit matching idea, original code):
 * a device announces a compatible string, drivers score how well they
 * match it, and the best score wins the probe. Exact match beats a
 * family prefix match, no match means no driver.
 */
#define SWIPPKIT_MATCH_NONE 0
#define SWIPPKIT_MATCH_FAMILY 50
#define SWIPPKIT_MATCH_EXACT 100

typedef struct {
    const char *compatible;
    const swippkit_driver_t *driver;
} swippkit_device_t;

int swippkit_match_score(const char *driver_name, const char *compatible);
kern_return_t swippkit_match_device(swippkit_registry_t *registry,
                                    swippkit_device_t *device);

#endif
