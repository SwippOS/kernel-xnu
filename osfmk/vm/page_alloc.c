#include "page_alloc.h"

static int page_is_used(const page_allocator_t *alloc, uint32_t page) {
    return (alloc->bitmap[page / 8u] >> (page % 8u)) & 1u;
}

static void page_set(page_allocator_t *alloc, uint32_t page, int used) {
    if (used)
        alloc->bitmap[page / 8u] |= (uint8_t)(1u << (page % 8u));
    else
        alloc->bitmap[page / 8u] &= (uint8_t)~(1u << (page % 8u));
}

kern_return_t page_allocator_init(page_allocator_t *alloc, uint8_t *bitmap,
                                  uint32_t page_count) {
    if (alloc == NULL || bitmap == NULL || page_count == 0)
        return KERN_INVALID_ARGUMENT;
    alloc->bitmap = bitmap;
    alloc->page_count = page_count;
    alloc->free_count = page_count;
    alloc->hint = 0;
    for (uint32_t i = 0; i < (page_count + 7u) / 8u; i++) bitmap[i] = 0;
    return KERN_SUCCESS;
}

kern_return_t page_alloc(page_allocator_t *alloc, uint32_t *page_out) {
    if (alloc == NULL || page_out == NULL) return KERN_INVALID_ARGUMENT;
    if (alloc->free_count == 0) return KERN_NO_SPACE;
    for (uint32_t n = 0; n < alloc->page_count; n++) {
        uint32_t page = (alloc->hint + n) % alloc->page_count;
        if (!page_is_used(alloc, page)) {
            page_set(alloc, page, 1);
            alloc->free_count--;
            alloc->hint = page + 1u;
            *page_out = page;
            return KERN_SUCCESS;
        }
    }
    return KERN_NO_SPACE;
}

kern_return_t page_free(page_allocator_t *alloc, uint32_t page) {
    if (alloc == NULL || page >= alloc->page_count) return KERN_INVALID_ARGUMENT;
    if (!page_is_used(alloc, page)) return KERN_INVALID_ARGUMENT;
    page_set(alloc, page, 0);
    alloc->free_count++;
    if (page < alloc->hint) alloc->hint = page;
    return KERN_SUCCESS;
}
