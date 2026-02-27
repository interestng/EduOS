#ifndef _LIBC_ASSERT_H
#define _LIBC_ASSERT_H

// Doom has very few asserts, and usually we just print an error and exit
#define assert(expr) \
    if (!(expr)) { \
        printf("Assertion failed: %s, file %s, line %d\n", #expr, __FILE__, __LINE__); \
        exit(1); \
    }

#endif
