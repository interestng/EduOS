#ifndef _LIBC_STDLIB_H
#define _LIBC_STDLIB_H

typedef unsigned int size_t;

#ifndef NULL
#define NULL ((void*)0)
#endif

// Memory allocation
void* malloc(size_t size);
void free(void* ptr);
void* calloc(size_t count, size_t size);
void* realloc(void* ptr, size_t new_size);

// Conversions
int atoi(const char* s);
long strtol(const char* nptr, char** endptr, int base);
double atof(const char* str);
int system(const char* command);

// Math
int abs(int x);

// Random
void srand(unsigned int seed);
int rand(void);
#define RAND_MAX 0x7FFFFFFF

// Sorting
void qsort(void* base, size_t nmemb, size_t size, int (*compar)(const void*, const void*));

// Process control
void exit(int status);

#endif
