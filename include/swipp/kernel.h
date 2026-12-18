#ifndef SWIPP_KERNEL_H
#define SWIPP_KERNEL_H

#include <stddef.h>
#include <stdint.h>

#define SWIPP_KERNEL_NAME "kernel-xnu"
#define SWIPP_KERNEL_VERSION "0.3.0"
#define SWIPP_PAGE_SIZE 4096u

typedef int kern_return_t;
#define KERN_SUCCESS 0
#define KERN_FAILURE 1
#define KERN_INVALID_ARGUMENT 4
#define KERN_NO_SPACE 8
#define KERN_NOT_FOUND 9
#define KERN_WOULD_BLOCK 10

#endif
