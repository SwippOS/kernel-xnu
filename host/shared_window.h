#ifndef SWIPP_HOST_SHARED_WINDOW_H
#define SWIPP_HOST_SHARED_WINDOW_H

#include "swipp/kernel.h"

/*
 * Shared window: a page-aligned slice of the host carve-out that both
 * sides may map at once, so bulk data (a framebuffer, audio samples, a
 * disk block) moves without copying through a channel. The kernel owns
 * the bookkeeping: windows are carved from the carve-out in order, may
 * not overlap, and a window is either read-only or read-write -- never
 * executable, so shared data cannot become shared code.
 */
#define SWIPP_SHARED_WINDOW_MAX 16u
#define SWIPP_SHARED_READ  (1u << 0)
#define SWIPP_SHARED_WRITE (1u << 1)

typedef struct {
    uint64_t offset; /* byte offset inside the carve-out */
    uint64_t size;   /* whole pages */
    uint32_t flags;  /* SWIPP_SHARED_READ / SWIPP_SHARED_WRITE */
    int in_use;
} swipp_shared_window_t;

typedef struct {
    uint64_t carveout_size;
    swipp_shared_window_t windows[SWIPP_SHARED_WINDOW_MAX];
    uint32_t count;
} swipp_shared_windows_t;

void swipp_shared_windows_init(swipp_shared_windows_t *windows,
                               uint64_t carveout_size);

/*
 * Reserve the first free page-aligned run of size bytes. Returns the
 * window index through index_out. Sizes are rounded up to whole pages;
 * a zero size and unknown flag bits are rejected.
 */
kern_return_t swipp_shared_window_alloc(swipp_shared_windows_t *windows,
                                        uint64_t size, uint32_t flags,
                                        uint32_t *index_out);
kern_return_t swipp_shared_window_free(swipp_shared_windows_t *windows,
                                       uint32_t index);
const swipp_shared_window_t *swipp_shared_window_get(
    const swipp_shared_windows_t *windows, uint32_t index);

#endif
