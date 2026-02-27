#include "../include/process.h"
#include "../include/pmm.h"
#include "../include/screen.h"
#include "../include/serial.h"

ProcessControlBlock process_table[MAX_PROCESSES];
int current_pid = -1;
int process_count = 0;

// The idle task that just halts the CPU if no other work exists
void idle_task() {
    while (1) {
        __asm__ __volatile__("hlt");
    }
}

void init_scheduler() {
    for (int i = 0; i < MAX_PROCESSES; i++) {
        process_table[i].state = PROCESS_EMPTY;
    }
    
    // Create the Kernel Idle Process
    create_kernel_process(idle_task);
    
    // Set the first process to running
    current_pid = 0;
    process_table[0].state = PROCESS_RUNNING;
    
    // Note: The timer tick (IRQ0) interrupt will implicitly launch multitasking from here.
}

int create_kernel_process(void (*entry_point)(void)) {
    if (process_count >= MAX_PROCESSES) return -1;
    
    int pid = -1;
    for (int i = 0; i < MAX_PROCESSES; i++) {
        if (process_table[i].state == PROCESS_EMPTY) {
            pid = i;
            break;
        }
    }
    if (pid == -1) return -1;
    
    ProcessControlBlock* pcb = &process_table[pid];
    
    // Kernel Stack
    pcb->kernel_stack_base = (uint32_t)pmm_alloc_page();
    pcb->kernel_stack_top = pcb->kernel_stack_base + PROCESS_STACK_SIZE;
    pcb->is_user_process = 0;
    
    pcb->pid = pid;
    pcb->state = PROCESS_READY;
    pcb->eflags = 0x202; // IF enabled
    pcb->eip = (uint32_t)entry_point;
    
    uint32_t* stack = (uint32_t*)pcb->kernel_stack_top;
    
    // Hardware IRET Frame
    // For Ring 0 to Ring 0 process switches, the CPU does not pop SS and ESP.
    // The hardware IRET instruction relies on the CS RPL to determine privilege level changes.
    // Since this is a kernel thread (CS=0x08), it expects only EFLAGS, CS, and EIP.
    *(--stack) = pcb->eflags;      // EFLAGS
    *(--stack) = 0x08;             // CS
    *(--stack) = pcb->eip;         // EIP
    
    *(--stack) = 0; // Error Code
    *(--stack) = 32; // Interrupt Number
    
    // PUSHA Frame
    *(--stack) = 0; // EAX
    *(--stack) = 0; // ECX
    *(--stack) = 0; // EDX
    *(--stack) = 0; // EBX
    *(--stack) = 0; // ESP
    *(--stack) = 0; // EBP
    *(--stack) = 0; // ESI
    *(--stack) = 0; // EDI
    
    *(--stack) = 0x10; // DS
    
    pcb->esp = (uint32_t)stack;
    process_count++;
    return pid;
}

int create_user_process(uint32_t entry_point, uint32_t user_stack_top) {
    if (process_count >= MAX_PROCESSES) return -1;
    
    int pid = -1;
    for (int i = 0; i < MAX_PROCESSES; i++) {
        if (process_table[i].state == PROCESS_EMPTY) {
            pid = i;
            break;
        }
    }
    if (pid == -1) return -1;
    
    ProcessControlBlock* pcb = &process_table[pid];
    
    // A user process needs TWO stacks: a User Stack (allocated via ELF loading) and a Kernel Stack (for interrupts)
    pcb->kernel_stack_base = (uint32_t)pmm_alloc_page();
    pcb->kernel_stack_top = pcb->kernel_stack_base + PROCESS_STACK_SIZE;
    
    pcb->user_stack_top = user_stack_top;
    pcb->is_user_process = 1;
    
    pcb->pid = pid;
    pcb->state = PROCESS_READY;
    pcb->eflags = 0x202; // IF enabled
    pcb->eip = entry_point;
    
    // The dummy frame goes onto the *Kernel* Stack, because during schedule(), the CPU is in Ring 0.
    uint32_t* stack = (uint32_t*)pcb->kernel_stack_top;
    
    // Hardware IRET Frame (Ring 0 -> Ring 3 pushes SS, ESP, EFLAGS, CS, EIP)
    *(--stack) = 0x23;             // User SS (Ring 3 Data Segment | RPL 3)
    *(--stack) = pcb->user_stack_top; // User ESP
    *(--stack) = pcb->eflags;      // EFLAGS
    *(--stack) = 0x1B;             // User CS (Ring 3 Code Segment | RPL 3)
    *(--stack) = pcb->eip;         // EIP
    
    *(--stack) = 0; // Error Code
    *(--stack) = 32; // Interrupt Number
    
    // PUSHA Frame
    *(--stack) = 0; // EAX
    *(--stack) = 0; // ECX
    *(--stack) = 0; // EDX
    *(--stack) = 0; // EBX
    *(--stack) = 0; // ESP
    *(--stack) = 0; // EBP
    *(--stack) = 0; // ESI
    *(--stack) = 0; // EDI
    
    *(--stack) = 0x23; // DS
    
    pcb->esp = (uint32_t)stack;
    process_count++;
    return pid;
}

uint32_t schedule(uint32_t esp) {
    if (process_count <= 1 || current_pid == -1) {
        return esp; // Nothing to switch to
    }
    
    ProcessControlBlock* current = &process_table[current_pid];
    
    // Save the hardware ESP of the current process
    current->esp = esp;

    if (current->state == PROCESS_RUNNING) {
        current->state = PROCESS_READY;
    }
    
    // CHOOSE NEXT PROCESS (Round Robin)
    int next_pid = current_pid;
    do {
        next_pid = (next_pid + 1) % MAX_PROCESSES;
    } while (process_table[next_pid].state != PROCESS_READY);
    
    current_pid = next_pid;
    ProcessControlBlock* next = &process_table[next_pid];
    next->state = PROCESS_RUNNING;
    
    // Update the hardware TSS completely. When an interrupt occurs while 'next' 
    // is executing in Ring 3, the CPU will switch to Ring 0 and load esp0 as the stack.
    extern void tss_set_stack(uint32_t kernel_ss, uint32_t kernel_esp);
    tss_set_stack(0x10, next->kernel_stack_top);
    
    // Return the hardware ESP of the new process
    return next->esp;
}

void process_exit(void) {
    if (current_pid <= 0) {
        // pid 0 is the idle task, it shouldn't exit
        return;
    }
    
    // Clean up process
    ProcessControlBlock* pcb = &process_table[current_pid];
    pcb->state = PROCESS_DEAD;
    process_count--;
    
    klog("Process terminated gracefully.");
    
    // Clear the doom_running flag so the desktop environment can resume
    extern volatile int doom_running;
    doom_running = 0;
    
    // Force a scheduler context switch instantly
    // The scheduler will not pick this dead process again
    __asm__ __volatile__("int $32");
    
    // We should never reach here
    while (1) {
        __asm__ __volatile__("hlt");
    }
}

