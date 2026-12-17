#include "console.h"

void klog_init(klog_t *log) {
    if (log == NULL) return;
    log->head = 0;
    log->length = 0;
}

void klog_write(klog_t *log, const char *text) {
    if (log == NULL || text == NULL) return;
    for (uint32_t i = 0; text[i] != '\0'; i++) {
        uint32_t tail = (log->head + log->length) % KLOG_CAPACITY;
        log->buffer[tail] = text[i];
        if (log->length < KLOG_CAPACITY)
            log->length++;
        else
            log->head = (log->head + 1u) % KLOG_CAPACITY;
    }
}

uint32_t klog_read(const klog_t *log, char *out, uint32_t capacity) {
    if (log == NULL || out == NULL || capacity == 0) return 0;
    uint32_t count = log->length < capacity - 1u ? log->length : capacity - 1u;
    for (uint32_t i = 0; i < count; i++)
        out[i] = log->buffer[(log->head + i) % KLOG_CAPACITY];
    out[count] = '\0';
    return count;
}
