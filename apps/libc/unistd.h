#ifndef _LIBC_UNISTD_H
#define _LIBC_UNISTD_H

typedef unsigned int size_t;
typedef int ssize_t;
typedef int off_t;

int close(int fd);
ssize_t read(int fd, void* buf, size_t count);
ssize_t write(int fd, const void* buf, size_t count);
off_t lseek(int fd, off_t offset, int whence);
int access(const char* path, int mode);
int mkdir(const char* path, int mode);

// access() mode constants
#define F_OK 0
#define R_OK 4
#define W_OK 2
#define X_OK 1

#endif
