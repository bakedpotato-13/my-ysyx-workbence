#ifndef __NPC_FTRACE_H__
#define __NPC_FTRACE_H__

#include <stdint.h>
#include <stdbool.h>

#ifdef __cplusplus
extern "C" {
#endif

#ifndef FTRACE_BUF_SIZE
#define FTRACE_BUF_SIZE 4096
#endif

#ifndef FTRACE_MAX_FUNC
#define FTRACE_MAX_FUNC 4096
#endif

typedef struct {
  uint32_t pc;
  uint32_t func_addr;
  char type[8];     // "call"/"ret"
  char name[128];
} FtraceLog;

typedef struct {
  uint32_t addr;
  uint32_t size;
  char name[128];
} FuncSymbol;

// ELF symbol load
void elf_load_symbols(const char* path);

// query
const char* find_func_name(uint32_t addr);

// record/output
void ftrace_record(uint32_t pc, uint32_t target_addr, const char *type, const char *name);
void ftrace_output(void);

// per-instruction hook (RISC-V)
void ftrace_step(uint32_t pc, uint32_t instr, uint32_t reg_ra, uint32_t rs1_val);

// optional: clear state
void ftrace_clear(void);

#ifdef __cplusplus
}
#endif

#endif