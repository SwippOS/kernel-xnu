#include <assert.h>
#include <stdio.h>
#include <string.h>
#include "../osfmk/kern/task.h"
#include "../osfmk/kern/thread.h"
#include "../osfmk/kern/sched.h"
#include "../osfmk/kern/ipc_port.h"
#include "../osfmk/vm/page_alloc.h"
#include "../bsd/kern/process.h"
#include "../bsd/kern/syscall.h"
#include "../swippkit/registry.h"
#include "../boot/boot_info.h"
#include "../libkern/string.h"
#include "../libkern/console.h"

static kern_return_t probe_ok(void *context) {
    (void)context;
    return KERN_SUCCESS;
}

int main(void) {
    task_t task;
    thread_t low, high, aged;
    assert(task_create(&task, 1) == KERN_SUCCESS);
    assert(thread_create_with_priority(&low, &task, 1, 10) == KERN_SUCCESS);
    assert(thread_create_with_priority(&high, &task, 2, 20) == KERN_SUCCESS);
    assert(thread_create_with_priority(&aged, &task, 3, 10) == KERN_SUCCESS);
    assert(task.thread_count == 3);

    /* Wave scheduler: priority wins, then aging lifts the waiter. */
    sched_queue_t queue;
    sched_init(&queue);
    assert(sched_enqueue(&queue, &low) == KERN_SUCCESS);
    assert(sched_enqueue(&queue, &high) == KERN_SUCCESS);
    assert(sched_pick_next(&queue) == &high);
    assert(sched_pick_next(&queue) == &low);
    sched_init(&queue);
    assert(sched_enqueue(&queue, &aged) == KERN_SUCCESS);
    assert(sched_enqueue(&queue, &high) == KERN_SUCCESS);
    for (int i = 0; i < 40; i++) sched_tick(&queue);
    assert(sched_effective_priority(&aged) == 20);
    high.wait_ticks = 0; /* high was running elsewhere, only aged waited */
    assert(sched_pick_next(&queue) == &aged);

    /* IPC port ring: FIFO order, full and empty are reported. */
    ipc_port_t port;
    assert(ipc_port_allocate(&port, 42, 2) == KERN_SUCCESS);
    mach_msg_header_t msg = {0, sizeof(msg), 42, 7, 100};
    mach_msg_header_t out;
    assert(ipc_port_send(&port, &msg) == KERN_SUCCESS);
    msg.id = 101;
    assert(ipc_port_send(&port, &msg) == KERN_SUCCESS);
    assert(ipc_port_send(&port, &msg) == KERN_NO_SPACE);
    assert(ipc_port_receive(&port, &out) == KERN_SUCCESS && out.id == 100);
    assert(ipc_port_receive(&port, &out) == KERN_SUCCESS && out.id == 101);
    assert(ipc_port_receive(&port, &out) == KERN_WOULD_BLOCK);

    /* Physical page allocator. */
    uint8_t bitmap[2];
    page_allocator_t alloc;
    uint32_t page_a, page_b;
    assert(page_allocator_init(&alloc, bitmap, 16) == KERN_SUCCESS);
    assert(page_alloc(&alloc, &page_a) == KERN_SUCCESS);
    assert(page_alloc(&alloc, &page_b) == KERN_SUCCESS);
    assert(page_a != page_b && alloc.free_count == 14);
    assert(page_free(&alloc, page_a) == KERN_SUCCESS);
    assert(page_free(&alloc, page_a) == KERN_INVALID_ARGUMENT);

    /* BSD layer: process plus syscall dispatch. */
    process_t proc;
    assert(process_init(&proc, 1, 0) == KERN_SUCCESS);
    syscall_context_t context = {&proc, 0};
    assert(syscall_dispatch(&context, SYS_SWIPP_GETPID, 0, 0) == KERN_SUCCESS);
    assert(context.result == 1);
    assert(syscall_dispatch(&context, 999, 0, 0) == KERN_NOT_FOUND);

    /* SwippKit driver registry. */
    swippkit_registry_t registry;
    swippkit_registry_init(&registry);
    assert(swippkit_register(&registry, "swipp-console", probe_ok) == KERN_SUCCESS);
    assert(swippkit_register(&registry, "swipp-console", probe_ok) ==
           KERN_INVALID_ARGUMENT);
    assert(swippkit_find(&registry, "swipp-console") != NULL);
    assert(swippkit_find(&registry, "missing") == NULL);

    /* Boot handoff and early log. */
    boot_info_t boot = {SWIPP_BOOT_MAGIC, 1, 0, 0, 0, 0, NULL};
    assert(boot_info_is_valid(&boot));
    klog_t log;
    char text[64];
    klog_init(&log);
    klog_write(&log, "SwippOS ");
    klog_write(&log, "kernel-xnu");
    assert(klog_read(&log, text, sizeof(text)) == 18);
    assert(strcmp(text, "SwippOS kernel-xnu") == 0);
    assert(k_strlen("SwippOS") == 7);

    printf("%s %s smoke test passed\n", SWIPP_KERNEL_NAME, SWIPP_KERNEL_VERSION);
    return 0;
}
