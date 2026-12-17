#include "ipc_port.h"

kern_return_t ipc_port_allocate(ipc_port_t *port, mach_port_t name, uint32_t limit) {
    if (port == NULL || name == MACH_PORT_NULL || limit == 0 ||
        limit > IPC_PORT_QUEUE_MAX)
        return KERN_INVALID_ARGUMENT;
    port->name = name;
    port->queue_limit = limit;
    port->queued = 0;
    port->head = 0;
    return KERN_SUCCESS;
}

kern_return_t ipc_port_send(ipc_port_t *port, const mach_msg_header_t *message) {
    if (port == NULL || message == NULL) return KERN_INVALID_ARGUMENT;
    if (port->queued >= port->queue_limit) return KERN_NO_SPACE;
    uint32_t tail = (port->head + port->queued) % IPC_PORT_QUEUE_MAX;
    port->messages[tail] = *message;
    port->queued++;
    return KERN_SUCCESS;
}

kern_return_t ipc_port_receive(ipc_port_t *port, mach_msg_header_t *message_out) {
    if (port == NULL || message_out == NULL) return KERN_INVALID_ARGUMENT;
    if (port->queued == 0) return KERN_WOULD_BLOCK;
    *message_out = port->messages[port->head];
    port->head = (port->head + 1u) % IPC_PORT_QUEUE_MAX;
    port->queued--;
    return KERN_SUCCESS;
}
