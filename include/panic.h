#ifndef PANIC_H
#define PANIC_H

void kernel_panic(const char* message, const char* file, int line);
void klog(const char* message);

#define PANIC(msg) kernel_panic(msg, __FILE__, __LINE__)
#define ASSERT(b) ((b) ? (void)0 : kernel_panic("Assertion failed: " #b, __FILE__, __LINE__))

#endif
