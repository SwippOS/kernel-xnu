#include "vfs.h"
#include "../../libkern/string.h"

static int name_equal(const char *a, const char *b) {
    while (*a && *b && *a == *b) { a++; b++; }
    return *a == *b;
}

void vfs_init(vfs_t *vfs) {
    if (!vfs) return;
    for (uint32_t i = 0; i < VFS_VNODE_MAX; i++) vfs->vnodes[i].in_use = 0;
    vfs->count = 0;
}

kern_return_t vfs_create(vfs_t *vfs, const char *name, vnode_type_t type) {
    if (!vfs || !name || !name[0]) return KERN_INVALID_ARGUMENT;
    if (k_strlen(name) >= VFS_NAME_MAX) return KERN_INVALID_ARGUMENT;
    if (type != VNODE_FILE && type != VNODE_DIRECTORY)
        return KERN_INVALID_ARGUMENT;
    if (vfs_lookup(vfs, name)) return KERN_INVALID_ARGUMENT;
    for (uint32_t i = 0; i < VFS_VNODE_MAX; i++) {
        if (!vfs->vnodes[i].in_use) {
            vnode_t *node = &vfs->vnodes[i];
            uint32_t j = 0;
            while (name[j]) { node->name[j] = name[j]; j++; }
            node->name[j] = '\0';
            node->type = type;
            node->size = 0;
            node->in_use = 1;
            vfs->count++;
            return KERN_SUCCESS;
        }
    }
    return KERN_NO_SPACE;
}

vnode_t *vfs_lookup(vfs_t *vfs, const char *name) {
    if (!vfs || !name) return NULL;
    for (uint32_t i = 0; i < VFS_VNODE_MAX; i++) {
        if (vfs->vnodes[i].in_use && name_equal(vfs->vnodes[i].name, name))
            return &vfs->vnodes[i];
    }
    return NULL;
}

kern_return_t vfs_remove(vfs_t *vfs, const char *name) {
    vnode_t *node = vfs_lookup(vfs, name);
    if (!node) return KERN_NOT_FOUND;
    node->in_use = 0;
    vfs->count--;
    return KERN_SUCCESS;
}
