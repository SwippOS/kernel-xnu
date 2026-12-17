#ifndef SWIPP_PAGE_ALLOC_H
#define SWIPP_PAGE_ALLOC_H

#include "swipp/kernel.h"

/* Bitmap physical page allocator over a caller supplied bitmap. */
typedef struct {
    uint8_t *bitmap;
    uint32_t page_count;
    uint32_t free_count;
    uint32_t hint;
} page_allocator_t;

kern_return_t page_allocator_init(page_allocator_t *alloc, uint8_t *bitmap,
                                  uint32_t page_count);
kern_return_t page_alloc(page_allocator_t *alloc, uint32_t *page_out);
kern_return_t page_free(page_allocator_t *alloc, uint32_t page);

#endif
