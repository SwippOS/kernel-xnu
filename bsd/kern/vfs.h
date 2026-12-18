#ifndef SWIPP_VFS_H
#define SWIPP_VFS_H

#include "swipp/kernel.h"

/*
 * BSD-like VFS layer (concept borrowed from XNU, code original): a
 * flat vnode table is the first step, real mounts and path walking
 * come after the installer can hand over a filesystem image.
 */
#define VFS_VNODE_MAX 64u
#define VFS_NAME_MAX 32u

typedef enum { VNODE_FILE = 1, VNODE_DIRECTORY = 2 } vnode_type_t;

typedef struct {
    char name[VFS_NAME_MAX];
    vnode_type_t type;
    uint64_t size;
    int in_use;
} vnode_t;

typedef struct {
    vnode_t vnodes[VFS_VNODE_MAX];
    uint32_t count;
} vfs_t;

void vfs_init(vfs_t *vfs);
kern_return_t vfs_create(vfs_t *vfs, const char *name, vnode_type_t type);
kern_return_t vfs_remove(vfs_t *vfs, const char *name);
vnode_t *vfs_lookup(vfs_t *vfs, const char *name);

#endif
