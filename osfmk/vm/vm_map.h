#ifndef SWIPP_VM_MAP_H
#define SWIPP_VM_MAP_H

#include "swipp/kernel.h"

/*
 * Mach-like VM map (concept borrowed from XNU, code original): a task
 * address space is a sorted list of non-overlapping regions, each with
 * its own protection. Paging itself arrives later; this layer only
 * decides what may live where.
 */
#define VM_MAP_REGION_MAX 32u
#define SWIPP_VM_READ 0x1u
#define SWIPP_VM_WRITE 0x2u
#define SWIPP_VM_EXECUTE 0x4u

typedef struct {
    uint64_t start;
    uint64_t size;
    uint32_t protection;
    int in_use;
} vm_region_t;

typedef struct {
    vm_region_t regions[VM_MAP_REGION_MAX];
    uint32_t count;
} vm_map_t;

void vm_map_init(vm_map_t *map);
kern_return_t vm_map_insert(vm_map_t *map, uint64_t start, uint64_t size,
                            uint32_t protection);
kern_return_t vm_map_remove(vm_map_t *map, uint64_t start);
const vm_region_t *vm_map_lookup(const vm_map_t *map, uint64_t address);
kern_return_t vm_map_protect(vm_map_t *map, uint64_t start,
                             uint32_t protection);

#endif
