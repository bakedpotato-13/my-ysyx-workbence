#ifndef __DISASM_H__
#define __DISASM_H__
//想要搭建类似于我们nemu实现的反汇编功能
#include <stdint.h>

void init_disasm();
void disassemble(char *str, int size, uint64_t pc, uint8_t *code, int nbyte);
#endif