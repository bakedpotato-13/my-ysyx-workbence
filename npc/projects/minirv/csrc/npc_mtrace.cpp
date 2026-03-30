// npc_mtrace.c
#include <stdio.h>
#include <stdint.h>
#include <stdlib.h>
#include <stdbool.h>
#include <sys/stat.h>


#ifdef CONFIG_MTRACE

#ifdef __cplusplus
extern "C" {
#endif

static FILE *mtrace_fp = NULL;

static void ensure_mtrace_dir() {
    // 确保 build 目录存在
    struct stat st = {0};
    if (stat("build", &st) == -1) {
        mkdir("build", 0755);
    }
}

static void mtrace_open() {
    if (!mtrace_fp) {
        ensure_mtrace_dir();
        mtrace_fp = fopen("minirv/build/mtrace-log.txt", "w");
        if (!mtrace_fp) {
            fprintf(stderr, "[mtrace] Failed to open minirv/build/mtrace-log.txt, fallback to stdout\n");
            mtrace_fp = stdout;
        }
    }
}

void mtrace_close() {
    if (mtrace_fp && mtrace_fp != stdout) fclose(mtrace_fp);
    mtrace_fp = NULL;
}

// 你暴露出来的接口
void mtrace_mem_read(uint32_t addr, int len, uint32_t ret_val, const char *info) {
    mtrace_open();
    fprintf(mtrace_fp, "mtrace: read addr=0x%08x len=%d ret=0x%08x%s%s\n",
            addr, len, ret_val,
            info ? " " : "",
            info ? info : "");
    // fflush(mtrace_fp); // 可选: 实时写盘
}

void mtrace_mem_write(uint32_t addr, int len, uint32_t val, uint8_t mask, const char *info) {
    mtrace_open();
    fprintf(mtrace_fp, "mtrace: write addr=0x%08x len=%d data=0x%08x mask=0x%02x%s%s\n",
            addr, len, val, mask,
            info ? " " : "",
            info ? info : "");
    // fflush(mtrace_fp);
}

#ifdef __cplusplus
}
#endif

#else // 非mtrace模式下接口变空操作
void mtrace_mem_read(uint32_t addr, int len, uint32_t ret_val, const char *info) { (void)addr; (void)len; (void)ret_val; (void)info; }
void mtrace_mem_write(uint32_t addr, int len, uint32_t val, uint8_t mask, const char *info) { (void)addr; (void)len; (void)val; (void)mask; (void)info; }
static void mtrace_close() {}
#endif