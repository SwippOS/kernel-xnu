#include "device.h"

static int text_equal(const char *a, const char *b) {
    while (*a && *b && *a == *b) { a++; b++; }
    return *a == *b;
}

static int has_family_prefix(const char *name, const char *compatible) {
    /* "swipp-console" family-matches device "swipp-console-v2". */
    while (*name && *compatible && *name == *compatible) {
        name++; compatible++;
    }
    return *name == '\0' && *compatible == '-';
}

int swippkit_match_score(const char *driver_name, const char *compatible) {
    if (!driver_name || !compatible) return SWIPPKIT_MATCH_NONE;
    if (text_equal(driver_name, compatible)) return SWIPPKIT_MATCH_EXACT;
    if (has_family_prefix(driver_name, compatible))
        return SWIPPKIT_MATCH_FAMILY;
    return SWIPPKIT_MATCH_NONE;
}

kern_return_t swippkit_match_device(swippkit_registry_t *registry,
                                    swippkit_device_t *device) {
    if (!registry || !device || !device->compatible)
        return KERN_INVALID_ARGUMENT;
    const swippkit_driver_t *best = NULL;
    int best_score = SWIPPKIT_MATCH_NONE;
    for (uint32_t i = 0; i < registry->count; i++) {
        int score = swippkit_match_score(registry->drivers[i].name,
                                         device->compatible);
        if (score > best_score) {
            best_score = score;
            best = &registry->drivers[i];
        }
    }
    if (!best) return KERN_NOT_FOUND;
    device->driver = best;
    return best->probe((void *)device);
}
