# Roadmap

1. Boot protocol and early console (boot_info handoff exists, console next)
2. Physical memory manager and paging (page allocator and VM map exist, paging next)
3. Tasks, threads, and the wave scheduler (policy done in C and Rust)
4. IPC ports and Mach-like messages (ring queue done, blocking next)
5. BSD-like syscalls, VFS and signals (dispatch, vnode table and signals done, mounts next)
6. SwippKit drivers: console, keyboard, block device for the installer
   (registry and device matching done, real drivers next)
7. Clock, timers and semaphores (done, blocking waits next)
8. Host interface for hosted runs (services, channels and shared windows
   done, a real host backend next)
