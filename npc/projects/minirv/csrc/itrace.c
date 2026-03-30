#include "itrace.h"
#include "disasm.h"
#include <stdio.h>
#include <string.h>
#include <stdlib.h>
#include <sys/stat.h>
#include <unistd.h>

#define ITRACE_BUF_SIZE 1024

typedef struct {
  uint32_t pc;
  uint32_t inst;
  char disasm[128];
} ItraceLog;

static ItraceLog itrace_buf[ITRACE_BUF_SIZE];
static int itrace_cnt = 0;
static FILE* itrace_fp = NULL;
static char log_path_cache[256] = "minirv/build/itrace-log.txt";

static void ensure_build_dir() {
    struct stat st = {0};
    if (stat("minirv/build", &st) == -1) {
        mkdir("minirv/build", 0755);
    }
}

void itrace_init(const char* log_path) {
#ifdef CONFIG_ITRACE
    ensure_build_dir();
    if (log_path && log_path[0]) {
        strncpy(log_path_cache, log_path, sizeof(log_path_cache) - 1);
        log_path_cache[sizeof(log_path_cache)-1] = '\0';
    }
    itrace_fp = fopen(log_path_cache, "w");
    if(!itrace_fp) {
        fprintf(stderr, "[itrace] Failed to open log file %s, fallback to stdout\n", log_path_cache);
        itrace_fp = stdout;
    }
#endif
}

// void itrace_record(uint32_t pc, uint32_t inst) {
// #ifdef CONFIG_ITRACE
//   printf("[itrace_record] pc=0x%x inst=0x%x\n", pc, inst);
//   if (itrace_cnt < ITRACE_BUF_SIZE) {
//     itrace_buf[itrace_cnt].pc = pc;
//     itrace_buf[itrace_cnt].inst = inst;
//     disassemble(itrace_buf[itrace_cnt].disasm, sizeof(itrace_buf[itrace_cnt].disasm), pc, (uint8_t*)&inst, 4);
//     itrace_cnt++;
//   } else {
//     // 一般不会超，超了直接输出
//     itrace_output();
//     itrace_cnt = 0;
//   }
// #endif
// }

void itrace_record(uint32_t pc, uint32_t inst) {
#ifdef CONFIG_ITRACE
    char disasm[128];
    disassemble(disasm, sizeof(disasm), pc, (uint8_t*)&inst, 4);
    FILE* out = itrace_fp ? itrace_fp : stdout;
    fprintf(out, "PC=0x%08x, Inst=0x%08x : %s\n", pc, inst, disasm);
    // fflush(out); // 如果你想每条都 flush 一次避免崩溃丢log，可以加上，正常建议不用
#endif
}

void itrace_output(void) {
#ifdef CONFIG_ITRACE
    FILE* out = itrace_fp ? itrace_fp : stdout;
    fprintf(out, "\n=== Instruction Trace Log (itrace) ===\n");
    for(int i = 0; i < itrace_cnt; ++i)
        fprintf(out, "[%4d] PC=0x%08x, Inst=0x%08x : %s\n", i,
                itrace_buf[i].pc, itrace_buf[i].inst, itrace_buf[i].disasm);
    fprintf(out, "=== End of itrace ===\n");

    fflush(out);
    if(out != stdout) fclose(out); // 如果不是stdout则关闭
    itrace_fp = NULL;
    itrace_cnt = 0;
#endif
}