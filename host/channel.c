#include "channel.h"

void swipp_channel_init(swipp_channel_t *channel) {
    if (channel == NULL) return;
    for (uint32_t i = 0; i < SWIPP_CHANNEL_CAPACITY; i++) {
        channel->bytes[i] = 0;
    }
    channel->head = 0;
    channel->tail = 0;
    channel->count = 0;
    channel->reader_waiting = 0;
    channel->writer_waiting = 0;
    channel->reader_wakeups = 0;
    channel->writer_wakeups = 0;
}

uint32_t swipp_channel_available(const swipp_channel_t *channel) {
    return channel == NULL ? 0 : channel->count;
}

uint32_t swipp_channel_free(const swipp_channel_t *channel) {
    return channel == NULL ? 0 : SWIPP_CHANNEL_CAPACITY - channel->count;
}

kern_return_t swipp_channel_write(swipp_channel_t *channel,
                                  const uint8_t *bytes, size_t length,
                                  size_t *written) {
    if (channel == NULL || written == NULL) return KERN_INVALID_ARGUMENT;
    if (bytes == NULL && length != 0) return KERN_INVALID_ARGUMENT;
    *written = 0;
    if (length == 0) return KERN_SUCCESS;
    if (channel->count == SWIPP_CHANNEL_CAPACITY) {
        channel->writer_waiting = 1;
        return KERN_WOULD_BLOCK;
    }
    while (*written < length && channel->count < SWIPP_CHANNEL_CAPACITY) {
        channel->bytes[channel->tail] = bytes[*written];
        channel->tail = (channel->tail + 1u) % SWIPP_CHANNEL_CAPACITY;
        channel->count++;
        (*written)++;
    }
    if (channel->reader_waiting) {
        channel->reader_waiting = 0;
        channel->reader_wakeups++;
    }
    return KERN_SUCCESS;
}

kern_return_t swipp_channel_read(swipp_channel_t *channel, uint8_t *bytes,
                                 size_t length, size_t *read_count) {
    if (channel == NULL || read_count == NULL) return KERN_INVALID_ARGUMENT;
    if (bytes == NULL && length != 0) return KERN_INVALID_ARGUMENT;
    *read_count = 0;
    if (length == 0) return KERN_SUCCESS;
    if (channel->count == 0) {
        channel->reader_waiting = 1;
        return KERN_WOULD_BLOCK;
    }
    while (*read_count < length && channel->count != 0) {
        bytes[*read_count] = channel->bytes[channel->head];
        channel->head = (channel->head + 1u) % SWIPP_CHANNEL_CAPACITY;
        channel->count--;
        (*read_count)++;
    }
    if (channel->writer_waiting) {
        channel->writer_waiting = 0;
        channel->writer_wakeups++;
    }
    return KERN_SUCCESS;
}
