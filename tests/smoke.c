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
#include "../osfmk/vm/vm_map.h"
#include "../osfmk/kern/clock.h"
#include "../osfmk/kern/semaphore.h"
#include "../bsd/kern/vfs.h"
#include "../bsd/kern/signal.h"
#include "../swippkit/device.h"
#include "../host/host_if.h"
#include "../host/channel.h"
#include "../host/shared_window.h"

static kern_return_t probe_ok(void *context) {
    (void)context;
    return KERN_SUCCESS;
}

static uint64_t host_deadline;
static uint32_t host_ipi_cpu;
static char host_console[16];
static swipp_host_fault_t host_last_fault;
static kern_return_t host_timer(void *context, uint64_t deadline) {
    (void)context;
    host_deadline = deadline;
    return KERN_SUCCESS;
}
static kern_return_t host_ipi(void *context, uint32_t cpu) {
    (void)context;
    host_ipi_cpu = cpu;
    return KERN_SUCCESS;
}
static kern_return_t host_console_write(void *context, const uint8_t *bytes,
                                        size_t length) {
    (void)context;
    if (length >= sizeof(host_console)) return KERN_NO_SPACE;
    memcpy(host_console, bytes, length);
    host_console[length] = '\0';
    return KERN_SUCCESS;
}
static kern_return_t host_fault(void *context,
                                const swipp_host_fault_t *fault) {
    (void)context;
    host_last_fault = *fault;
    return KERN_SUCCESS;
}

static int timer_order[4];
static int timer_count;
static void timer_fired(void *context) {
    timer_order[timer_count++] = (int)(uintptr_t)context;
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

    /* VM map: regions, overlap and W^X are enforced. */
    vm_map_t map;
    vm_map_init(&map);
    assert(vm_map_insert(&map, 0x1000, 0x2000, SWIPP_VM_READ) == KERN_SUCCESS);
    assert(vm_map_insert(&map, 0x2000, 0x1000, SWIPP_VM_READ) ==
           KERN_INVALID_ARGUMENT);
    assert(vm_map_insert(&map, 0x4000, 0x1000,
                         SWIPP_VM_WRITE | SWIPP_VM_EXECUTE) ==
           KERN_INVALID_ARGUMENT);
    assert(vm_map_lookup(&map, 0x1fff) != NULL);
    assert(vm_map_lookup(&map, 0x3000) == NULL);
    assert(vm_map_protect(&map, 0x1000, SWIPP_VM_READ | SWIPP_VM_WRITE) ==
           KERN_SUCCESS);
    assert(vm_map_remove(&map, 0x1000) == KERN_SUCCESS && map.count == 0);

    /* Clock: timers fire in deadline order. */
    kernel_clock_t clock;
    clock_init(&clock);
    timer_count = 0;
    assert(clock_timer_after(&clock, 30, timer_fired, (void *)(uintptr_t)3) ==
           KERN_SUCCESS);
    assert(clock_timer_after(&clock, 10, timer_fired, (void *)(uintptr_t)1) ==
           KERN_SUCCESS);
    assert(clock_advance(&clock, 15) == 1 && timer_order[0] == 1);
    assert(clock_advance(&clock, 20) == 1 && timer_order[1] == 3);
    assert(clock_now(&clock) == 35 && clock.pending == 0);

    /* Semaphore: waiters are remembered, signal wakes them first. */
    semaphore_t sem;
    semaphore_init(&sem, 1);
    assert(semaphore_wait(&sem) == KERN_SUCCESS);
    assert(semaphore_wait(&sem) == KERN_WOULD_BLOCK && sem.waiters == 1);
    assert(semaphore_signal(&sem) == KERN_SUCCESS && sem.waiters == 0);
    assert(semaphore_try_wait(&sem) == KERN_WOULD_BLOCK);

    /* VFS vnode table. */
    vfs_t vfs;
    vfs_init(&vfs);
    assert(vfs_create(&vfs, "kernel", VNODE_FILE) == KERN_SUCCESS);
    assert(vfs_create(&vfs, "kernel", VNODE_FILE) == KERN_INVALID_ARGUMENT);
    assert(vfs_create(&vfs, "etc", VNODE_DIRECTORY) == KERN_SUCCESS);
    assert(vfs_lookup(&vfs, "etc")->type == VNODE_DIRECTORY);
    assert(vfs_remove(&vfs, "kernel") == KERN_SUCCESS && vfs.count == 1);

    /* Signals: blocked ones wait, SIGKILL never blocks. */
    signal_state_t signals;
    signal_state_init(&signals, &proc);
    assert(signal_send(&signals, SWIPP_SIGTERM) == KERN_SUCCESS);
    assert(signal_block(&signals, SWIPP_SIGTERM) == KERN_SUCCESS);
    assert(signal_deliver_next(&signals) == 0);
    assert(signal_send(&signals, SWIPP_SIGKILL) == KERN_SUCCESS);
    assert(signal_deliver_next(&signals) == SWIPP_SIGKILL);

    /* SwippKit matching: exact beats family, unknown finds nothing. */
    swippkit_device_t device = {"swipp-console-v2", NULL};
    assert(swippkit_match_score("swipp-console", "swipp-console") ==
           SWIPPKIT_MATCH_EXACT);
    assert(swippkit_match_device(&registry, &device) == KERN_SUCCESS);
    assert(device.driver != NULL);
    swippkit_device_t unknown = {"other-hardware", NULL};
    assert(swippkit_match_device(&registry, &unknown) == KERN_NOT_FOUND);

    /* Host interface: capabilities gate every service request. */
    swipp_host_if_t host = {0};
    host.capabilities = SWIPP_HOST_CAP_MEMORY | SWIPP_HOST_CAP_TIMER |
                        SWIPP_HOST_CAP_IPI | SWIPP_HOST_CAP_FAULTS |
                        SWIPP_HOST_CAP_CONSOLE | SWIPP_HOST_CAP_CHANNELS |
                        SWIPP_HOST_CAP_SHARED;
    host.cpu_count = 4;
    host.memory.base = 0x40000000u;
    host.memory.size = 64u * 1024u * 1024u;
    host.arm_timer = host_timer;
    host.send_ipi = host_ipi;
    host.write_console = host_console_write;
    host.on_fault = host_fault;
    assert(swipp_host_if_validate(&host) == KERN_SUCCESS);
    assert(swipp_host_arm_timer(&host, 12345) == KERN_SUCCESS);
    assert(host_deadline == 12345);
    assert(swipp_host_send_ipi(&host, 3) == KERN_SUCCESS && host_ipi_cpu == 3);
    assert(swipp_host_send_ipi(&host, 4) == KERN_INVALID_ARGUMENT);
    assert(swipp_host_write_console(&host, (const uint8_t *)"hi", 2) ==
           KERN_SUCCESS);
    assert(strcmp(host_console, "hi") == 0);
    swipp_host_fault_t fault = {SWIPP_HOST_FAULT_PAGE, 2, 0xdead000, 0};
    assert(swipp_host_deliver_fault(&host, &fault) == KERN_SUCCESS);
    assert(host_last_fault.address == 0xdead000);
    host.capabilities &= ~SWIPP_HOST_CAP_TIMER;
    assert(swipp_host_arm_timer(&host, 1) == KERN_NOT_FOUND);
    host.memory.base += 1; /* unaligned carve-out must be rejected */
    host.capabilities |= SWIPP_HOST_CAP_TIMER;
    assert(swipp_host_if_validate(&host) == KERN_INVALID_ARGUMENT);

    /* Byte channel: FIFO, partial transfers and wake-up bookkeeping. */
    swipp_channel_t channel;
    swipp_channel_init(&channel);
    uint8_t buffer[SWIPP_CHANNEL_CAPACITY];
    size_t moved = 0;
    assert(swipp_channel_read(&channel, buffer, 4, &moved) ==
           KERN_WOULD_BLOCK);
    assert(channel.reader_waiting == 1);
    assert(swipp_channel_write(&channel, (const uint8_t *)"wave", 4,
                               &moved) == KERN_SUCCESS);
    assert(moved == 4 && channel.reader_wakeups == 1);
    assert(swipp_channel_read(&channel, buffer, 2, &moved) == KERN_SUCCESS);
    assert(moved == 2 && memcmp(buffer, "wa", 2) == 0);
    memset(buffer, 'x', sizeof(buffer));
    assert(swipp_channel_write(&channel, buffer, sizeof(buffer), &moved) ==
           KERN_SUCCESS);
    assert(moved == SWIPP_CHANNEL_CAPACITY - 2);
    assert(swipp_channel_write(&channel, buffer, 1, &moved) ==
           KERN_WOULD_BLOCK);
    assert(channel.writer_waiting == 1);
    assert(swipp_channel_read(&channel, buffer, 2, &moved) == KERN_SUCCESS);
    assert(channel.writer_wakeups == 1);

    /* Shared windows: page rounding, first fit, reuse after free. */
    swipp_shared_windows_t windows;
    swipp_shared_windows_init(&windows, 16u * SWIPP_PAGE_SIZE);
    uint32_t first = 0, second = 0, third = 0;
    assert(swipp_shared_window_alloc(&windows, 1, SWIPP_SHARED_READ,
                                     &first) == KERN_SUCCESS);
    assert(swipp_shared_window_get(&windows, first)->size == SWIPP_PAGE_SIZE);
    assert(swipp_shared_window_alloc(&windows, 2u * SWIPP_PAGE_SIZE,
                                     SWIPP_SHARED_READ | SWIPP_SHARED_WRITE,
                                     &second) == KERN_SUCCESS);
    assert(swipp_shared_window_get(&windows, second)->offset ==
           SWIPP_PAGE_SIZE);
    assert(swipp_shared_window_alloc(&windows, SWIPP_PAGE_SIZE, 0, &third) ==
           KERN_INVALID_ARGUMENT);
    assert(swipp_shared_window_free(&windows, first) == KERN_SUCCESS);
    assert(swipp_shared_window_alloc(&windows, SWIPP_PAGE_SIZE,
                                     SWIPP_SHARED_WRITE, &third) ==
           KERN_SUCCESS);
    assert(swipp_shared_window_get(&windows, third)->offset == 0);
    assert(swipp_shared_window_alloc(&windows, 64u * SWIPP_PAGE_SIZE,
                                     SWIPP_SHARED_READ, &first) ==
           KERN_NO_SPACE);

    printf("%s %s smoke test passed\n", SWIPP_KERNEL_NAME, SWIPP_KERNEL_VERSION);
    return 0;
}
