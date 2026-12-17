#ifndef SWIPP_LIBKERN_CONSOLE_H
#define SWIPP_LIBKERN_CONSOLE_H

#include "swipp/kernel.h"

/* Fixed size early log ring, drained by the real console driver later. */
#define KLOG_CAPACITY 1024u

typedef struct {
    char buffer[KLOG_CAPACITY];
    uint32_t head;
    uint32_t length;
} klog_t;

void klog_init(klog_t *log);
void klog_write(klog_t *log, const char *text);
uint32_t klog_read(const klog_t *log, char *out, uint32_t capacity);

#endif
