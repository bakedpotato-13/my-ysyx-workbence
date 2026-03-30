#include "npc_dpi.h"

static uint32_t gpr[32];


#ifdef __cplusplus
extern "C" {
#endif

void npc_dpi_c_reg_export(int id, int value) {
    if(id >= 0 && id < 32) gpr[id] = value;
}

#ifdef __cplusplus
}
#endif

void npc_dpi_get_gpr(uint32_t *buf32) {
    for(int i=0; i < 32; i++) buf32[i] = gpr[i];
}


extern "C" int pmem_read(int addr);
extern "C" void pmem_write(int addr, int data, char mask);

uint32_t npc_dpi_pmem_read(uint32_t addr) {
    return (uint32_t)pmem_read(addr);
}

void npc_dpi_pmem_write(uint32_t addr, uint32_t data, uint8_t mask) {
    pmem_write(addr, data, mask);
}


