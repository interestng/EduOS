#ifndef _LIBC_SYS_STAT_H
#define _LIBC_SYS_STAT_H

typedef unsigned int mode_t;

struct stat {
    unsigned int st_size;
    unsigned int st_mode;
};

#define S_ISDIR(m) (0)  // We don't support directories
#define S_ISREG(m) (1)  // Everything is a regular file

static inline int stat(const char* path, struct stat* buf) { return -1; }
static inline int mkdir(const char* path, mode_t mode) { return -1; }

#endif
