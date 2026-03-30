#ifndef __NPC_DPI_H__
#define __NPC_DPI_H__
#include <stdint.h>

#ifdef __cplusplus
//告诉C++编译器用C的风格，防止找不到

extern "C" {
#endif

void npc_dpi_get_gpr(uint32_t *buf32);
uint32_t npc_dpi_pmem_read(uint32_t addr);
void npc_dpi_pmem_write(uint32_t addr, uint32_t data, uint8_t mask);

int pmem_read(int addr);
void pmem_write(int addr, int data, char mask);

#ifdef __cplusplus
}
#endif

#endif