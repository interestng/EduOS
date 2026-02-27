#include "stdio.h"
#include "string.h"
#include "stdlib.h"
#include "syscall.h"

// Standard streams
FILE _stdout_file = { .fd = 1, .eof = 0, .error = 0 };
FILE _stderr_file = { .fd = 2, .eof = 0, .error = 0 };

// --- File Operations --- //

FILE* fopen(const char* filename, const char* mode) {
    // We only support read mode for now (Doom reads WAD files)
    int flags = 0; // O_RDONLY
    
    int fd = _sys_open(filename, flags);
    if (fd < 0) return NULL;
    
    FILE* f = (FILE*)malloc(sizeof(FILE));
    if (!f) {
        _sys_close(fd);
        return NULL;
    }
    
    f->fd = fd;
    f->eof = 0;
    f->error = 0;
    return f;
}

int fclose(FILE* stream) {
    if (!stream || stream == stdout || stream == stderr) return EOF;
    int ret = _sys_close(stream->fd);
    free(stream);
    return ret;
}

size_t fread(void* ptr, size_t size, size_t count, FILE* stream) {
    if (!stream || size == 0 || count == 0) return 0;
    
    size_t total = size * count;
    int bytes = _sys_read(stream->fd, ptr, (int)total);
    
    if (bytes <= 0) {
        stream->eof = 1;
        return 0;
    }
    
    return (size_t)bytes / size;
}

size_t fwrite(const void* ptr, size_t size, size_t count, FILE* stream) {
    if (!stream || size == 0 || count == 0) return 0;
    
    size_t total = size * count;
    int bytes = _sys_write(stream->fd, ptr, (int)total);
    
    if (bytes < 0) {
        stream->error = 1;
        return 0;
    }
    
    return (size_t)bytes / size;
}

int fseek(FILE* stream, long offset, int whence) {
    if (!stream) return -1;
    int result = _sys_lseek(stream->fd, (int)offset, whence);
    if (result < 0) return -1;
    stream->eof = 0; // Clear EOF flag after successful seek
    return 0;
}

long ftell(FILE* stream) {
    if (!stream) return -1;
    return (long)_sys_lseek(stream->fd, 0, SEEK_CUR);
}

int feof(FILE* stream) {
    return stream ? stream->eof : 1;
}

int ferror(FILE* stream) {
    return stream ? stream->error : 1;
}

int fgetc(FILE* stream) {
    unsigned char c;
    size_t n = fread(&c, 1, 1, stream);
    return (n == 1) ? (int)c : EOF;
}

char* fgets(char* s, int n, FILE* stream) {
    if (!s || n <= 0 || !stream) return NULL;
    int i = 0;
    while (i < n - 1) {
        int c = fgetc(stream);
        if (c == EOF) {
            if (i == 0) return NULL;
            break;
        }
        s[i++] = (char)c;
        if (c == '\n') break;
    }
    s[i] = '\0';
    return s;
}

// --- Formatted Output (vsnprintf core) --- //

// Internal: convert integer to string in given base
static int _itoa(char* buf, int bufsize, long value, int base, int is_signed, int uppercase, int width, int precision, char pad) {
    char tmp[32];
    int i = 0;
    int negative = 0;
    unsigned long uval;
    
    if (is_signed && value < 0) {
        negative = 1;
        uval = (unsigned long)(-value);
    } else {
        uval = (unsigned long)value;
    }
    
    // Handle precision block
    if (uval == 0 && precision == 0) {
        // Nothing to print
    } else if (uval == 0) {
        tmp[i++] = '0';
    } else {
        while (uval > 0 && i < 31) {
            int digit = uval % base;
            if (digit < 10) tmp[i++] = '0' + digit;
            else tmp[i++] = (uppercase ? 'A' : 'a') + digit - 10;
            uval /= base;
        }
    }
    
    // Precision pads with zeros
    while (i < precision && i < 31) {
        tmp[i++] = '0';
    }
    
    if (negative) tmp[i++] = '-';
    
    // Width pads with 'pad'
    while (i < width && i < 31) {
        if (negative && pad == '0' && tmp[i-1] == '-') { // naive sign shift for %05d
            tmp[i-1] = '0';
            tmp[i++] = '-';
        } else {
            tmp[i++] = pad;
        }
    }
    
    // Reverse into buf
    int written = 0;
    for (int j = i - 1; j >= 0 && written < bufsize - 1; j--) {
        buf[written++] = tmp[j];
    }
    
    return written;
}

// Variadic argument handling via __builtin_va_*
typedef __builtin_va_list va_list;
#define va_start(ap, last) __builtin_va_start(ap, last)
#define va_arg(ap, type)   __builtin_va_arg(ap, type)
#define va_end(ap)         __builtin_va_end(ap)
#define va_copy(d, s)      __builtin_va_copy(d, s)

static int _vsnprintf(char* str, size_t size, const char* fmt, va_list ap) {
    size_t pos = 0;
    
    #define PUT(c) do { if (pos < size - 1) str[pos] = (c); pos++; } while(0)
    
    while (*fmt) {
        if (*fmt != '%') {
            PUT(*fmt++);
            continue;
        }
        fmt++; // Skip '%'
        
        // Parse flags
        char pad = ' ';
        if (*fmt == '0') { pad = '0'; fmt++; }
        
        // Parse width
        int width = 0;
        while (*fmt >= '0' && *fmt <= '9') {
            width = width * 10 + (*fmt - '0');
            fmt++;
        }
        
        // Parse precision
        int precision = -1;
        if (*fmt == '.') {
            fmt++;
            precision = 0;
            while (*fmt >= '0' && *fmt <= '9') {
                precision = precision * 10 + (*fmt - '0');
                fmt++;
            }
        }
        
        // Parse length modifier
        int is_long = 0;
        if (*fmt == 'l') { is_long = 1; fmt++; }
        
        // Parse specifier
        switch (*fmt) {
            case 'd':
            case 'i': {
                long val = is_long ? va_arg(ap, long) : (long)va_arg(ap, int);
                char tmp[32];
                int n = _itoa(tmp, sizeof(tmp), val, 10, 1, 0, width, precision, pad);
                for (int i = 0; i < n; i++) PUT(tmp[i]);
                break;
            }
            case 'u': {
                unsigned long val = is_long ? va_arg(ap, unsigned long) : (unsigned long)va_arg(ap, unsigned int);
                char tmp[32];
                int n = _itoa(tmp, sizeof(tmp), (long)val, 10, 0, 0, width, precision, pad);
                for (int i = 0; i < n; i++) PUT(tmp[i]);
                break;
            }
            case 'x': {
                unsigned long val = is_long ? va_arg(ap, unsigned long) : (unsigned long)va_arg(ap, unsigned int);
                char tmp[32];
                int n = _itoa(tmp, sizeof(tmp), (long)val, 16, 0, 0, width, precision, pad);
                for (int i = 0; i < n; i++) PUT(tmp[i]);
                break;
            }
            case 'X': {
                unsigned long val = is_long ? va_arg(ap, unsigned long) : (unsigned long)va_arg(ap, unsigned int);
                char tmp[32];
                int n = _itoa(tmp, sizeof(tmp), (long)val, 16, 0, 1, width, precision, pad);
                for (int i = 0; i < n; i++) PUT(tmp[i]);
                break;
            }
            case 'p': {
                unsigned long val = (unsigned long)va_arg(ap, void*);
                PUT('0'); PUT('x');
                char tmp[32];
                int n = _itoa(tmp, sizeof(tmp), (long)val, 16, 0, 0, 8, precision, '0');
                for (int i = 0; i < n; i++) PUT(tmp[i]);
                break;
            }
            case 's': {
                const char* s = va_arg(ap, const char*);
                if (!s) s = "(null)";
                while (*s) PUT(*s++);
                break;
            }
            case 'c': {
                char c = (char)va_arg(ap, int);
                PUT(c);
                break;
            }
            case '%':
                PUT('%');
                break;
            default:
                PUT('%');
                PUT(*fmt);
                break;
        }
        fmt++;
    }
    
    #undef PUT
    
    if (size > 0) str[pos < size ? pos : size - 1] = '\0';
    return (int)pos;
}

int snprintf(char* str, size_t size, const char* fmt, ...) {
    va_list ap;
    va_start(ap, fmt);
    int ret = _vsnprintf(str, size, fmt, ap);
    va_end(ap);
    return ret;
}

int vsnprintf(char* str, size_t size, const char* fmt, va_list ap) {
    return _vsnprintf(str, size, fmt, ap);
}

int sprintf(char* str, const char* fmt, ...) {
    va_list ap;
    va_start(ap, fmt);
    int ret = _vsnprintf(str, 4096, fmt, ap); // Assume 4KB max
    va_end(ap);
    return ret;
}

int printf(const char* fmt, ...) {
    char buf[1024];
    va_list ap;
    va_start(ap, fmt);
    int ret = _vsnprintf(buf, sizeof(buf), fmt, ap);
    va_end(ap);
    _sys_write(1, buf, ret > 1023 ? 1023 : ret);
    return ret;
}

int fprintf(FILE* stream, const char* fmt, ...) {
    char buf[1024];
    va_list ap;
    va_start(ap, fmt);
    int ret = _vsnprintf(buf, sizeof(buf), fmt, ap);
    va_end(ap);
    _sys_write(stream->fd, buf, ret > 1023 ? 1023 : ret);
    return ret;
}

int vfprintf(FILE* stream, const char* fmt, va_list ap) {
    char buf[1024];
    int ret = _vsnprintf(buf, sizeof(buf), fmt, ap);
    _sys_write(stream->fd, buf, ret > 1023 ? 1023 : ret);
    return ret;
}

int fflush(FILE* stream) {
    // We don't buffer file writes yet, so this is a no-op that succeeds
    return 0;
}

int puts(const char* s) {
    int len = (int)strlen(s);
    _sys_write(1, s, len);
    _sys_write(1, "\n", 1);
    return len + 1;
}

int putchar(int c) {
    char ch = (char)c;
    _sys_write(1, &ch, 1);
    return c;
}

// --- Minimal sscanf (only supports %d and %s) --- //

int sscanf(const char* str, const char* fmt, ...) {
    va_list ap;
    va_start(ap, fmt);
    int count = 0;
    
    while (*fmt && *str) {
        if (*fmt == '%') {
            fmt++;
            if (*fmt == 'd') {
                int* out = va_arg(ap, int*);
                *out = atoi(str);
                count++;
                // Skip past the number
                if (*str == '-') str++;
                while (*str >= '0' && *str <= '9') str++;
            } else if (*fmt == 's') {
                char* out = va_arg(ap, char*);
                while (*str && *str != ' ' && *str != '\n') *out++ = *str++;
                *out = '\0';
                count++;
            }
            fmt++;
        } else {
            if (*fmt != *str) break;
            fmt++; str++;
        }
    }
    
    va_end(ap);
    return count;
}
