#ifndef SWIPP_BOOT_INFO_H
#define SWIPP_BOOT_INFO_H

#include "swipp/kernel.h"

/* Handed from the SwippOS installer/bootloader to the kernel entry point. */
#define SWIPP_BOOT_MAGIC 0x53574950u /* "SWIP" */

typedef struct {
    uint64_t base;
    uint64_t length;
    uint32_t type; /* 1 = usable RAM, other values reserved */
    uint32_t reserved;
} boot_memory_region_t;

typedef struct {
    uint32_t magic;
    uint32_t version;
    uint64_t framebuffer_base;
    uint32_t framebuffer_width;
    uint32_t framebuffer_height;
    uint32_t memory_region_count;
    const boot_memory_region_t *memory_regions;
} boot_info_t;

static inline int boot_info_is_valid(const boot_info_t *info) {
    return info != NULL && info->magic == SWIPP_BOOT_MAGIC && info->version == 1u;
}

#endif
