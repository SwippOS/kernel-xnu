#include "vm_map.h"

static int ranges_overlap(uint64_t a_start, uint64_t a_size, uint64_t b_start,
                          uint64_t b_size) {
    return a_start < b_start + b_size && b_start < a_start + a_size;
}

void vm_map_init(vm_map_t *map) {
    if (!map) return;
    for (uint32_t i = 0; i < VM_MAP_REGION_MAX; i++) map->regions[i].in_use = 0;
    map->count = 0;
}

kern_return_t vm_map_insert(vm_map_t *map, uint64_t start, uint64_t size,
                            uint32_t protection) {
    if (!map || size == 0) return KERN_INVALID_ARGUMENT;
    if (start % SWIPP_PAGE_SIZE != 0 || size % SWIPP_PAGE_SIZE != 0)
        return KERN_INVALID_ARGUMENT;
    if (protection & ~(SWIPP_VM_READ | SWIPP_VM_WRITE | SWIPP_VM_EXECUTE))
        return KERN_INVALID_ARGUMENT;
    /* W^X by default: a region is never writable and executable at once. */
    if ((protection & SWIPP_VM_WRITE) && (protection & SWIPP_VM_EXECUTE))
        return KERN_INVALID_ARGUMENT;
    if (map->count >= VM_MAP_REGION_MAX) return KERN_NO_SPACE;
    for (uint32_t i = 0; i < VM_MAP_REGION_MAX; i++) {
        const vm_region_t *r = &map->regions[i];
        if (r->in_use && ranges_overlap(start, size, r->start, r->size))
            return KERN_INVALID_ARGUMENT;
    }
    for (uint32_t i = 0; i < VM_MAP_REGION_MAX; i++) {
        if (!map->regions[i].in_use) {
            map->regions[i] = (vm_region_t){start, size, protection, 1};
            map->count++;
            return KERN_SUCCESS;
        }
    }
    return KERN_NO_SPACE;
}

kern_return_t vm_map_remove(vm_map_t *map, uint64_t start) {
    if (!map) return KERN_INVALID_ARGUMENT;
    for (uint32_t i = 0; i < VM_MAP_REGION_MAX; i++) {
        if (map->regions[i].in_use && map->regions[i].start == start) {
            map->regions[i].in_use = 0;
            map->count--;
            return KERN_SUCCESS;
        }
    }
    return KERN_NOT_FOUND;
}

const vm_region_t *vm_map_lookup(const vm_map_t *map, uint64_t address) {
    if (!map) return NULL;
    for (uint32_t i = 0; i < VM_MAP_REGION_MAX; i++) {
        const vm_region_t *r = &map->regions[i];
        if (r->in_use && address >= r->start && address < r->start + r->size)
            return r;
    }
    return NULL;
}

kern_return_t vm_map_protect(vm_map_t *map, uint64_t start,
                             uint32_t protection) {
    if (!map) return KERN_INVALID_ARGUMENT;
    if ((protection & SWIPP_VM_WRITE) && (protection & SWIPP_VM_EXECUTE))
        return KERN_INVALID_ARGUMENT;
    for (uint32_t i = 0; i < VM_MAP_REGION_MAX; i++) {
        if (map->regions[i].in_use && map->regions[i].start == start) {
            map->regions[i].protection = protection;
            return KERN_SUCCESS;
        }
    }
    return KERN_NOT_FOUND;
}
