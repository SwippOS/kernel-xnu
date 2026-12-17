# kernel-xnu

![SwippOS wave](https://avatars.githubusercontent.com/u/370337466?s=200&v=4)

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

## Layout

- `osfmk/kern/` - tasks, threads, wave scheduler, IPC ports
- `osfmk/vm/` - physical page allocator
- `osfmk/mach/` - Mach-like message types
- `bsd/kern/` - BSD-like processes and syscall dispatch
- `swippkit/` - driver registry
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
