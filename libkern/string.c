#include "string.h"

size_t k_strlen(const char *s) {
    size_t n = 0;
    if (s == NULL) return 0;
    while (s[n] != '\0') n++;
    return n;
}

void *k_memset(void *dst, int value, size_t count) {
    unsigned char *p = dst;
    for (size_t i = 0; i < count; i++) p[i] = (unsigned char)value;
    return dst;
}
