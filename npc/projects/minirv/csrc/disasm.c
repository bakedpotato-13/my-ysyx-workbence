#include "disasm.h"

#ifdef CONFIG_ITRACE
#include <capstone/capstone.h>
#include <assert.h>

//尝试添加类似于nemu的反汇编功能支持itrace

static csh handle;

void init_disasm() {
    cs_arch arch = CS_ARCH_RISCV;
    cs_mode mode = CS_MODE_RISCV32; // RV32E属于RISC-V32
    int ret = cs_open(arch, mode, &handle);
    assert(ret == CS_ERR_OK);
}

void disassemble(char *str, int size, uint64_t pc, uint8_t *code, int nbyte) {
    cs_insn *insn;
    size_t count = cs_disasm(handle, code, nbyte, pc, 0, &insn);
    if(count == 1) {
        int off = snprintf(str, size, "%s", insn->mnemonic);
        if(insn->op_str[0] != '\0')
            snprintf(str+off, size-off, "\t%s", insn->op_str);
        cs_free(insn, count);
    } else {
        snprintf(str, size, "<invalid>");
    }
}
#else
void init_disasm() {}
void disassemble(char *str, int size, uint64_t pc, uint8_t *code, int nbyte) {
    if (str && size>0) str[0] = '\0';
}
#endif