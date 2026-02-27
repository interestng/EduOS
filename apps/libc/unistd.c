#include "unistd.h"
#include "fcntl.h"
#include "syscall.h"
#include "string.h"
#include "stdlib.h"
#include "stdio.h"
#include "errno.h"

// POSIX wrappers that redirect to our syscall interface
// These are needed because Doom's source code uses raw POSIX calls in some places

int close(int fd) {
    return _sys_close(fd);
}

ssize_t read(int fd, void* buf, size_t count) {
    return _sys_read(fd, buf, (int)count);
}

ssize_t write(int fd, const void* buf, size_t count) {
    return _sys_write(fd, buf, (int)count);
}

off_t lseek(int fd, off_t offset, int whence) {
    return _sys_lseek(fd, offset, whence);
}

int open(const char* path, int flags, ...) {
    return _sys_open(path, flags);
}

int access(const char* path, int mode) {
    // Try to open and close the file to check existence
    int fd = _sys_open(path, 0);
    if (fd < 0) return -1;
    _sys_close(fd);
    return 0;
}

// Doom calls remove() on save game files — stub it out
int remove(const char* path) {
    return -1; // Not supported
}

// Doom calls rename() on save game files — stub it out  
int rename(const char* oldpath, const char* newpath) {
    return -1; // Not supported
}
