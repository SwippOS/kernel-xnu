#ifndef SWIPP_MACH_MESSAGE_H
#define SWIPP_MACH_MESSAGE_H

#include <stdint.h>

typedef uint32_t mach_port_t;
#define MACH_PORT_NULL ((mach_port_t)0)

typedef struct {
    uint32_t bits;
    uint32_t size;
    mach_port_t remote_port;
    mach_port_t local_port;
    uint32_t id;
} mach_msg_header_t;

#endif
