#include "shared_window.h"

static uint64_t round_up_to_page(uint64_t size) {
    uint64_t pages = size / SWIPP_PAGE_SIZE;
    if (size % SWIPP_PAGE_SIZE != 0) pages++;
    return pages * SWIPP_PAGE_SIZE;
}

static int overlaps(const swipp_shared_window_t *window, uint64_t offset,
                    uint64_t size) {
    return offset < window->offset + window->size &&
           window->offset < offset + size;
}

void swipp_shared_windows_init(swipp_shared_windows_t *windows,
                               uint64_t carveout_size) {
    if (windows == NULL) return;
    windows->carveout_size = carveout_size;
    windows->count = 0;
    for (uint32_t i = 0; i < SWIPP_SHARED_WINDOW_MAX; i++) {
        windows->windows[i].offset = 0;
        windows->windows[i].size = 0;
        windows->windows[i].flags = 0;
        windows->windows[i].in_use = 0;
    }
}

kern_return_t swipp_shared_window_alloc(swipp_shared_windows_t *windows,
                                        uint64_t size, uint32_t flags,
                                        uint32_t *index_out) {
    if (windows == NULL || index_out == NULL) return KERN_INVALID_ARGUMENT;
    if (size == 0) return KERN_INVALID_ARGUMENT;
    if (flags == 0 || (flags & ~(SWIPP_SHARED_READ | SWIPP_SHARED_WRITE)) != 0) {
        return KERN_INVALID_ARGUMENT;
    }
    uint64_t rounded = round_up_to_page(size);
    if (rounded > windows->carveout_size) return KERN_NO_SPACE;

    uint32_t slot = SWIPP_SHARED_WINDOW_MAX;
    for (uint32_t i = 0; i < SWIPP_SHARED_WINDOW_MAX; i++) {
        if (!windows->windows[i].in_use) {
            slot = i;
            break;
        }
    }
    if (slot == SWIPP_SHARED_WINDOW_MAX) return KERN_NO_SPACE;

    /* First fit: try offset 0, then just past every live window. */
    for (uint32_t attempt = 0; attempt <= SWIPP_SHARED_WINDOW_MAX; attempt++) {
        uint64_t offset = 0;
        if (attempt != 0) {
            const swipp_shared_window_t *prev = &windows->windows[attempt - 1];
            if (!prev->in_use) continue;
            offset = prev->offset + prev->size;
        }
        if (offset + rounded > windows->carveout_size) continue;
        int blocked = 0;
        for (uint32_t i = 0; i < SWIPP_SHARED_WINDOW_MAX; i++) {
            const swipp_shared_window_t *other = &windows->windows[i];
            if (other->in_use && overlaps(other, offset, rounded)) {
                blocked = 1;
                break;
            }
        }
        if (blocked) continue;
        windows->windows[slot].offset = offset;
        windows->windows[slot].size = rounded;
        windows->windows[slot].flags = flags;
        windows->windows[slot].in_use = 1;
        windows->count++;
        *index_out = slot;
        return KERN_SUCCESS;
    }
    return KERN_NO_SPACE;
}

kern_return_t swipp_shared_window_free(swipp_shared_windows_t *windows,
                                       uint32_t index) {
    if (windows == NULL || index >= SWIPP_SHARED_WINDOW_MAX) {
        return KERN_INVALID_ARGUMENT;
    }
    if (!windows->windows[index].in_use) return KERN_INVALID_ARGUMENT;
    windows->windows[index].in_use = 0;
    windows->windows[index].size = 0;
    windows->count--;
    return KERN_SUCCESS;
}

const swipp_shared_window_t *swipp_shared_window_get(
    const swipp_shared_windows_t *windows, uint32_t index) {
    if (windows == NULL || index >= SWIPP_SHARED_WINDOW_MAX) return NULL;
    if (!windows->windows[index].in_use) return NULL;
    return &windows->windows[index];
}
