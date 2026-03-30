#ifndef __NPC_MTRACE_H__
#define __NPC_MTRACE_H__
#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

void mtrace_mem_read(uint32_t addr, int len, uint32_t ret_val, const char *info);
void mtrace_mem_write(uint32_t addr, int len, uint32_t val, uint8_t mask, const char *info);
void mtrace_close();

#ifdef __cplusplus
}
#endif

#endif