#ifndef __NPC_SDB_H__
#define __NPC_SDB_H__

#include <stdint.h>
struct Vtop;  // 前向声明

void sdb_mainloop(struct Vtop *top);

// uint32_t expr_pc();

#endif