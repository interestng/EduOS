// User-space Hello World application
// Uses the EduOS libc for system calls and standard functions

#include "libc/stdio.h"
#include "libc/string.h"
#include "libc/stdlib.h"

// Entry point called by crt0.asm
int main() {
    printf("\n==========================================\n");
    printf("HELLO FROM RING 3 USER SPACE!\n");
    printf("If you are seeing this, the ELF parser,\n");
    printf("Scheduler, and Software Interrupts work!\n");
    printf("==========================================\n\n");
    
    // Test libc functions
    printf("Testing libc: strlen(\"Hello\") = %d\n", (int)strlen("Hello"));
    printf("Testing libc: 2 + 2 = %d\n", 2 + 2);
    
    return 0;
}
