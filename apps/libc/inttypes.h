#ifndef _LIBC_INTTYPES_H
#define _LIBC_INTTYPES_H

#include <stdint.h>

// Format specifiers for printf (our printf doesn't fully support these, but it satisfies the compiler)
#define PRIi64 "ld"
#define PRId64 "ld"
#define PRIu64 "lu"
#define PRIx64 "lx"

#endif
