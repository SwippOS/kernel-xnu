#include "registry.h"

static int name_equal(const char *a, const char *b) {
    if (a == NULL || b == NULL) return 0;
    while (*a != '\0' && *a == *b) { a++; b++; }
    return *a == *b;
}

void swippkit_registry_init(swippkit_registry_t *registry) {
    if (registry == NULL) return;
    registry->count = 0;
}

kern_return_t swippkit_register(swippkit_registry_t *registry, const char *name,
                                swippkit_probe_t probe) {
    if (registry == NULL || name == NULL || probe == NULL)
        return KERN_INVALID_ARGUMENT;
    if (swippkit_find(registry, name) != NULL) return KERN_INVALID_ARGUMENT;
    if (registry->count >= SWIPPKIT_DRIVER_MAX) return KERN_NO_SPACE;
    registry->drivers[registry->count].name = name;
    registry->drivers[registry->count].probe = probe;
    registry->count++;
    return KERN_SUCCESS;
}

const swippkit_driver_t *swippkit_find(const swippkit_registry_t *registry,
                                       const char *name) {
    if (registry == NULL || name == NULL) return NULL;
    for (uint32_t i = 0; i < registry->count; i++) {
        if (name_equal(registry->drivers[i].name, name))
            return &registry->drivers[i];
    }
    return NULL;
}
