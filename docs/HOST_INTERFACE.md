# Host interface and borrowed concepts

SwippOS kernel-xnu is original MIT-licensed code. Like the rest of this
repository, it borrows *concepts* from other kernels and writes its own
implementation; it does not copy source code, headers, patches or
binaries from them.

## The concept taken from hosted kernels

Projects that run one kernel inside another (for example
[AFK-surf/xnulinux](https://github.com/AFK-surf/xnulinux), checked
2026-12-18) show a useful shape: the hosted kernel and its host meet at
one small, explicit interface instead of reaching into each other's
internals. The host lends memory, timers, CPU wake-ups and fault
delivery; byte channels carry console and control traffic; shared
memory windows carry bulk data without copying.

SwippOS takes that shape, with its own names and rules, as the Swipp
Host Interface (SHI) in `host/`:

- `host/host_if.h` — capability bits, a reserved memory carve-out,
  timer/IPI/console callbacks, and forwarded fault events. A host only
  advertises services it really provides, and every request fails
  cleanly when the service is absent.
- `host/channel.h` — a fixed byte ring between kernel and host.
  Neither side polls: an empty read or a full write records a waiter,
  and the other side's next transfer records one wake-up.
- `host/shared_window.h` — page-aligned, non-overlapping windows carved
  from the host memory block for bulk data. Windows are read-only or
  read-write, never executable.

The same interface is meant to serve bare metal, the SwippOS installer
and a future host-kernel port, so the kernel core never depends on one
machine's internals.

## License check (2026-12-18)

xnulinux has no single license; GitHub reports it as "Other". Its own
layout table splits the tree by directory, roughly:

- GPL-2.0-only: the Linux-side interface module, scripts, tools, tests
  and documentation.
- APSL-2.0: the XNU-side loader, the patches to Apple's XNU sources and
  most hosted drivers.
- BSD-2-Clause-Patent: a few drivers derived from another project.
- GPL-2.0-or-later and MIT: parts of the GPU bridge and upstream
  patches, each under its upstream license.

That mix is exactly why nothing was copied into this MIT repository:

- GPL code cannot be dropped into an MIT kernel while keeping the
  result MIT; a combined derivative would have to follow the GPL.
- APSL code carries its own notice and source-availability duties, and
  the XNU patches are modifications of Apple's sources, not standalone
  SwippOS material.
- Even the permissively licensed pieces would need their copyright and
  license notices preserved, and taking them would add foreign code to
  a kernel whose point is to be written here.

General architecture ideas are not code. Implementing the hosted-kernel
shape from scratch, as above, keeps kernel-xnu cleanly MIT with no
third-party obligations. If SwippOS ever wants actual code from a
project like that, it must be a deliberate, per-file decision with the
license text and notices carried along — never a silent copy.

macOS and XNU are trademarks of Apple Inc. SwippOS is not affiliated
with or endorsed by Apple, and this repository contains no Apple code.
