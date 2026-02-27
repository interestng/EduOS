#ifndef _LIBC_STDIO_H
#define _LIBC_STDIO_H

typedef unsigned int size_t;

#ifndef NULL
#define NULL ((void*)0)
#endif

#define EOF (-1)

#define SEEK_SET 0
#define SEEK_CUR 1
#define SEEK_END 2

int remove(const char* path);
int rename(const char* oldpath, const char* newpath);

// Simple FILE handle
typedef struct {
    int fd;          // Kernel file descriptor number
    int eof;         // End of file flag
    int error;       // Error flag
} FILE;

// Standard streams (placeholders — stdout/stderr write to fd 1/2)
extern FILE _stdout_file;
extern FILE _stderr_file;
#define stdout (&_stdout_file)
#define stderr (&_stderr_file)

// File operations
FILE* fopen(const char* filename, const char* mode);
int fclose(FILE* stream);
size_t fread(void* ptr, size_t size, size_t count, FILE* stream);
size_t fwrite(const void* ptr, size_t size, size_t count, FILE* stream);
int fseek(FILE* stream, long offset, int whence);
long ftell(FILE* stream);
int feof(FILE* stream);
int ferror(FILE* stream);
int fgetc(FILE* stream);
char* fgets(char* s, int n, FILE* stream);

int fflush(FILE* stream);

// Formatted output
int printf(const char* fmt, ...);
int fprintf(FILE* stream, const char* fmt, ...);
int sprintf(char* str, const char* fmt, ...);
int snprintf(char* str, size_t size, const char* fmt, ...);
int vfprintf(FILE* stream, const char* fmt, __builtin_va_list ap);
int vsnprintf(char* str, size_t size, const char* fmt, __builtin_va_list ap);
int puts(const char* s);
int putchar(int c);

// Formatted input (minimal)
int sscanf(const char* str, const char* fmt, ...);

#endif
