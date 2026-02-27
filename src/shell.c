#include "../include/kernel.h"
#include "../include/screen.h"
#include "../include/string.h"
#include "../include/system_calls.h"
#include "../include/fat16.h"
#include "../include/process.h"

void execute_command(char *input) {
    if (strcmp(input, "EOF") == 0) {
        kprint("Stopping the CPU. Bye!\n");
        __asm__ __volatile__("hlt");
    } else if (strcmp(input, "help") == 0) {
        kprint("EduOS Basic Commands:\n");
        kprint(" help  - Show this message\n");
        kprint(" clear - Clear the terminal screen\n");
        kprint(" ls    - List files on the ATA hard drive\n");
        kprint(" cat   - Read a file. Usage: cat FILENAME.EXT\n");
        kprint(" ps    - List active running processes\n");
        kprint(" ai    - Ask the AI host bridge. Usage: ai query\n");
        kprint(" EOF   - Halt the CPU\n");
    } else if (strcmp(input, "clear") == 0) {
        clear_screen();
    } else if (strcmp(input, "ls") == 0) {
        fat_list_dir();
    } else if (input[0] == 'p' && input[1] == 's' && (input[2] == '\0' || input[2] == ' ')) {
        extern int process_count;
        char count_str[16];
        kprint("Active Processes: ");
        int temp = process_count;
        int idx = 0;
        if (temp == 0) kprint("0");
        else {
            while (temp > 0) { count_str[idx++] = (temp % 10) + '0'; temp /= 10; }
            while (idx > 0) { char c[2] = {count_str[--idx], '\0'}; kprint(c); }
        }
        kprint("\nPID 0: idle_task [Ring 0]\n");
        kprint("PID 1: shell_input [Ring 0]\n");
    } else if (input[0] == 'c' && input[1] == 'a' && input[2] == 't' && input[3] == ' ') {
        char* filename = &input[4];
        uint8_t file_buf[512] = {0}; // Only reading first 512 bytes for demo
        int bytes = fat_read_file(filename, file_buf, 511);
        
        if (bytes < 0) {
            kprint("Error: File '");
            kprint(filename);
            kprint("' not found.\n");
        } else if (bytes == 0) {
            kprint("File is empty.\n");
        } else {
            file_buf[bytes] = '\0'; // ensure null termination for printing
            kprint((const char*)file_buf);
            kprint("\n");
        }
    } else if (input[0] == 'a' && input[1] == 'i' && input[2] == ' ') {
        // Simple command parsing: "ai [query]"
        char* prompt = &input[3];
        kprint("Sending query to AI Host Bridge...\n");
        
        char response_buffer[512];
        os_ask_tutor(prompt, response_buffer, 512);
        
        kprint("AI Response: ");
        kprint(response_buffer);
        kprint("\n");
        kprint("--- Request Finished ---\n");
    } else if (strlen(input) > 0) {
        kprint("Unknown command: ");
        kprint(input);
        kprint("\nType 'help' for available commands.\n");
    }
    kprint("> ");
}
