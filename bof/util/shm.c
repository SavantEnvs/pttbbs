/*
 * shm.c - POSIX SHM, in huge pages if the site asks (CONFIG_HUGEPAGES).
 *
 * Copyright (c) 2026 Hung-Te Lin (piaip) <hungte@gmail.com>
 * SPDX-License-Identifier: MIT
 */

#include <errno.h>
#include <fcntl.h>
#include <stdio.h>
#include <string.h>
#include <unistd.h>
#include <sys/mman.h>
#include <sys/stat.h>

#include "bof_config.h"
#include "bof_util.h"

#if IS_ENABLED(CONFIG_HUGEPAGES)
#define HUGEPAGE_DEFAULT_ALIGN (2UL * 1024 * 1024)

#if defined(__linux__)
#include <sys/vfs.h>
#ifndef HUGEPAGES_PATH
#define HUGEPAGES_PATH "/dev/hugepages"
#endif
#ifndef HUGETLBFS_MAGIC
#define HUGETLBFS_MAGIC 0x958458f6
#endif

static const char *
hugetlb_path(const char *name, char *buf, size_t sz)
{
    snprintf(buf, sz, "%s/%s", HUGEPAGES_PATH,
             name[0] == '/' ? name + 1 : name);
    return buf;
}
#elif defined(__FreeBSD__)
#ifndef SHM_LARGEPAGE_ALLOC_DEFAULT
#error "CONFIG_HUGEPAGES needs largepage SHM (FreeBSD 13+)."
#endif
#else
#error "CONFIG_HUGEPAGES is only supported on Linux and FreeBSD."
#endif
#endif /* CONFIG_HUGEPAGES */

int
bbs_shm_open(const char *name, int flags, mode_t mode)
{
#if IS_ENABLED(CONFIG_HUGEPAGES)
#if defined(__linux__)
    char path[PATHLEN];
    struct statfs sfs;

    hugetlb_path(name, path, sizeof(path));
    int fd = open(path, flags, mode);
    if (fd < 0) {
        if ((flags & O_CREAT) && errno != EEXIST)
            fprintf(stderr, "[shm] CONFIG_HUGEPAGES needs hugetlbfs mounted on "
                    "%s and writable by the BBS user: %s\n",
                    HUGEPAGES_PATH, strerror(errno));
        return -1;
    }
    if (fstatfs(fd, &sfs) < 0 ||
        (unsigned long)sfs.f_type != (unsigned long)HUGETLBFS_MAGIC ||
        sfs.f_bsize <= 0) {
        int saved = errno;
        fprintf(stderr, "[shm] %s is not on hugetlbfs (mount hugetlbfs on %s)\n",
                path, HUGEPAGES_PATH);
        close(fd);
        if ((flags & (O_CREAT | O_EXCL)) == (O_CREAT | O_EXCL))
            unlink(path);
        errno = saved ? saved : EINVAL;
        return -1;
    }
    return fd;
#elif defined(__FreeBSD__)
    if (flags & O_CREAT)
        return shm_create_largepage(name, flags, 1 /* 2MB superpage */,
                                    SHM_LARGEPAGE_ALLOC_DEFAULT, mode);
    return shm_open(name, flags, mode);
#endif
#else
    return shm_open(name, flags, mode);
#endif
}

int
bbs_shm_unlink(const char *name)
{
#if IS_ENABLED(CONFIG_HUGEPAGES) && defined(__linux__)
    char path[PATHLEN];
    return unlink(hugetlb_path(name, path, sizeof(path)));
#else
    return shm_unlink(name);
#endif
}

size_t
bbs_shm_round(int fd, size_t size)
{
#if IS_ENABLED(CONFIG_HUGEPAGES)
    size_t page = HUGEPAGE_DEFAULT_ALIGN;
#ifdef __linux__
    struct statfs sfs;
    if (fd >= 0 && fstatfs(fd, &sfs) == 0 && sfs.f_bsize > 0)
        page = (size_t)sfs.f_bsize;
#else
    (void)fd;
#endif
    return ((size + page - 1) / page) * page;
#else
    (void)fd;
    return size;
#endif
}

void *
bbs_shm_map(int fd, size_t size, int prot)
{
    int flags = MAP_SHARED;
#ifdef MAP_ALIGNED_SUPER
    flags |= MAP_ALIGNED_SUPER;
#endif
    void *p = mmap(NULL, size, prot, flags, fd, 0);
#if !IS_ENABLED(CONFIG_HUGEPAGES) && defined(MADV_HUGEPAGE)
    if (p != MAP_FAILED)
        madvise(p, size, MADV_HUGEPAGE);
#endif
    return p;
}
