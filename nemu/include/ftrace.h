#ifndef __FTRACE_H__
#define __FTRACE_H__

#include <stdint.h>
#include <stddef.h>

// 配置环形缓冲区大小和最大函数数目
#define FTRACE_BUF_SIZE 4096
#define FTRACE_MAX_FUNC 1024

// 单条ftrace记录
typedef struct {
  uint32_t pc;
  uint32_t func_addr;
  char type[8];   // "call" 或 "ret"
  char name[128]; // 函数名
} FtraceLog;

// 单条符号表记录
typedef struct {
    uint32_t addr;
    uint32_t size;
    char name[128];
} FuncSymbol;

// 外部变量与接口声明
extern FtraceLog   ftrace_buf[FTRACE_BUF_SIZE];
extern int         ftrace_cnt;

extern FuncSymbol  funcs[FTRACE_MAX_FUNC];
extern int         func_cnt;

// ELF加载与符号查找
void elf_load_symbols(const char* elf_path);
const char* find_func_name(uint32_t addr);

// ftrace相关记录与输出接口
void ftrace_record(uint32_t pc, uint32_t target_addr, const char *type, const char *name);
void ftrace_output(void);

// 指令判别与记录（以riscv32为例）
void ftrace_step(uint32_t pc, uint32_t instr, uint32_t reg_ra, uint32_t reg_val);

#endif // __FTRACE_H__
