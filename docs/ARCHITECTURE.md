# Architecture

SwippOS borrows the hybrid shape of XNU and then diverges:

| Layer | Borrowed idea | SwippOS custom part |
| --- | --- | --- |
| `osfmk/` | Mach core: tasks, threads, IPC ports, VM, clock, semaphores | Wave scheduler with aging, bitmap page allocator, W^X VM map |
| `bsd/` | BSD process/syscall/VFS/signal layer over Mach | Own syscall and signal numbering, no Darwin ABI promise |
| `swippkit/` | IOKit-style driver matching | Tiny registry, compatible-string scoring, probe callbacks |
| `libkern/` | In-kernel library | Early log ring before a console driver exists |
| `rust/` | - | Scheduler policy in `no_std` Rust, twin of the C policy |

Rules of the house:

1. Borrow concepts, never code. No Apple source, no copied headers.
2. C for the kernel core, Rust where it makes the strong parts stronger,
   anything else only where it clearly wins.
3. Every subsystem lands with a host-side test first; bootability comes
   after the logic is proven.
4. The installer (`SwippOS/installer-os`) hands over `boot/boot_info.h`;
   that structure is the contract between the two repositories.
