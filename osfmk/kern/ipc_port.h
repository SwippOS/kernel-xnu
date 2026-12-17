#ifndef SWIPP_IPC_PORT_H
#define SWIPP_IPC_PORT_H

#include "swipp/kernel.h"
#include "../mach/message.h"

#define IPC_PORT_QUEUE_MAX 16u

typedef struct {
    mach_port_t name;
    uint32_t queue_limit;
    uint32_t queued;
    uint32_t head;
    mach_msg_header_t messages[IPC_PORT_QUEUE_MAX];
} ipc_port_t;

kern_return_t ipc_port_allocate(ipc_port_t *port, mach_port_t name, uint32_t limit);
kern_return_t ipc_port_send(ipc_port_t *port, const mach_msg_header_t *message);
kern_return_t ipc_port_receive(ipc_port_t *port, mach_msg_header_t *message_out);

#endif
