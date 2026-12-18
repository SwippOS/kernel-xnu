#ifndef SWIPP_HOST_CHANNEL_H
#define SWIPP_HOST_CHANNEL_H

#include "swipp/kernel.h"

/*
 * Host byte channel: one fixed ring of bytes between the SwippOS kernel
 * and its host, for console input, logs and small control messages.
 * Neither side polls: a reader that finds the ring empty and a writer
 * that finds it full are remembered as waiters, and the other side's
 * next transfer records exactly one wake-up for them. The wake counters
 * make that contract testable on the host before real blocking exists.
 */
#define SWIPP_CHANNEL_CAPACITY 256u

typedef struct {
    uint8_t bytes[SWIPP_CHANNEL_CAPACITY];
    uint32_t head; /* next byte to read */
    uint32_t tail; /* next free slot to write */
    uint32_t count;
    int reader_waiting;
    int writer_waiting;
    uint32_t reader_wakeups;
    uint32_t writer_wakeups;
} swipp_channel_t;

void swipp_channel_init(swipp_channel_t *channel);
uint32_t swipp_channel_available(const swipp_channel_t *channel);
uint32_t swipp_channel_free(const swipp_channel_t *channel);

/*
 * Transfer up to length bytes and report how many moved. A zero-length
 * transfer always succeeds. When nothing can move, the caller is marked
 * as waiting and KERN_WOULD_BLOCK is returned instead of spinning.
 */
kern_return_t swipp_channel_write(swipp_channel_t *channel,
                                  const uint8_t *bytes, size_t length,
                                  size_t *written);
kern_return_t swipp_channel_read(swipp_channel_t *channel, uint8_t *bytes,
                                 size_t length, size_t *read_count);

#endif
