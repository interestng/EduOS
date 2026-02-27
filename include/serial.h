#ifndef SERIAL_H
#define SERIAL_H

#include <stdint.h>

#define COM1 0x3f8

void init_serial(void);
void serial_write_char(char a);
void serial_write_string(const char* str);
char serial_read_char(void);

#endif
