# kernel-xnu

![SwippOS wave](assets/icon.png)

The SwippOS kernel: a custom hybrid kernel that borrows the *shape* of XNU
(a Mach-like core with a BSD-like layer on top) and then does its own thing.
Strong parts are C, with Rust growing in next to them; other languages are
welcome where they are actually the right tool.

This is original SwippOS code. It is not Apple XNU, contains no Apple source
code, and is not affiliated with Apple. Concepts are borrowed, code is not.

## What is custom here

- **Wave scheduler** (`osfmk/kern/sched.c`, Rust twin in `rust/swipp-wave/`):
  priority first, but waiting threads age upward like a wave so nothing
  starves. The policy exists in both C and Rust on purpose.
- **SwippKit** (`swippkit/`): a tiny original driver registry, inspired by
  the XNU/IOKit split without copying it.
- **SwippOS syscall numbering** (`bsd/kern/syscall.c`): BSD-like layer, own
  numbers, no Darwin compatibility promise.
- Boot handoff (`boot/boot_info.h`) shared with the SwippOS installer.
- Mach-like VM map (`osfmk/vm/vm_map.c`) with W^X region protection,
  a monotonic clock with deadline timers (`osfmk/kern/clock.c`), and
  counting semaphores (`osfmk/kern/semaphore.c`).
- BSD-like VFS vnode table (`bsd/kern/vfs.c`) and signals with
  SwippOS numbering (`bsd/kern/signal.c`).
- SwippKit device matching (`swippkit/device.c`): exact compatible
  strings beat family matches, the winner probes the device.
- **Swipp Host Interface** (`host/`): one narrow, explicit boundary to
  whatever lends the kernel memory, timers, CPU wake-ups and fault
  delivery, plus byte channels and shared-memory windows for bulk data.
  The hosted-kernel shape is borrowed as a concept; the API and code are
  original. See `docs/HOST_INTERFACE.md` for the concept and the
  license check behind it.

## Layout

- `osfmk/kern/` - tasks, threads, wave scheduler, IPC ports
- `osfmk/vm/` - physical page allocator and VM map regions
- `osfmk/mach/` - Mach-like message types
- `bsd/kern/` - BSD-like processes, syscalls, VFS vnodes, signals
- `swippkit/` - driver registry
- `host/` - Swipp Host Interface: host services, byte channels, shared windows
- `libkern/` - in-kernel string helpers and the early log ring
- `boot/` - bootloader/installer handoff structures
- `rust/swipp-wave/` - scheduler policy in Rust (`no_std`)
- `include/swipp/` - public SwippOS kernel headers
- `tests/` - host-side smoke tests

## Build and test (host)

```sh
make test        # C kernel smoke test
make rust-test   # Rust scheduler policy tests
```

A bootable kernel image, paging, and real drivers are future work; see
`docs/ARCHITECTURE.md` and `docs/ROADMAP.md`.
