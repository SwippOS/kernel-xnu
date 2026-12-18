CC ?= cc
CFLAGS ?= -std=c11 -Wall -Wextra -Werror -Iinclude

SRCS := osfmk/kern/task.c osfmk/kern/thread.c osfmk/kern/sched.c \
        osfmk/kern/ipc_port.c osfmk/kern/clock.c osfmk/kern/semaphore.c \
        osfmk/vm/page_alloc.c osfmk/vm/vm_map.c \
        bsd/kern/process.c bsd/kern/syscall.c bsd/kern/vfs.c \
        bsd/kern/signal.c swippkit/registry.c swippkit/device.c libkern/string.c libkern/console.c \
        host/host_if.c host/channel.c host/shared_window.c
OBJS := $(SRCS:.c=.o)

all: libswipp_kernel.a

libswipp_kernel.a: $(OBJS)
	ar rcs $@ $(OBJS)

%.o: %.c
	$(CC) $(CFLAGS) -c $< -o $@

tests/smoke: tests/smoke.c libswipp_kernel.a
	$(CC) $(CFLAGS) $< -L. -lswipp_kernel -o $@

test: tests/smoke
	./tests/smoke

rust-test:
	cargo test --manifest-path rust/swipp-wave/Cargo.toml

clean:
	rm -f $(OBJS) libswipp_kernel.a tests/smoke

.PHONY: all test rust-test clean
