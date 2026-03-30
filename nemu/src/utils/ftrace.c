
#include "ftrace.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <elf.h>
#include <assert.h>

FtraceLog ftrace_buf[FTRACE_BUF_SIZE];
int ftrace_cnt = 0;
FuncSymbol funcs[FTRACE_MAX_FUNC];
int func_cnt = 0;

// -- ELF解析与符号表提取 --
void elf_load_symbols(const char* path) {
    printf("[ftrace] begin: elf_load_symbols with path = %s\n", path ? path : "(NULL)");

    FILE* fp = fopen(path, "rb");
    if (!fp) { printf("[ftrace] fopen FAIL! path = %s\n", path); return; }

    Elf32_Ehdr eh;
    size_t ret;
    ret = fread(&eh, 1, sizeof(Elf32_Ehdr), fp);
    if (ret != sizeof(Elf32_Ehdr)) {
        printf("[ftrace] fread ELF header FAIL! (ret=%lu, expect=%zu)\n", ret, sizeof(Elf32_Ehdr));
        fclose(fp);
        return;
    }
    printf("[ftrace] ELF header loaded magic = %02x %02x %02x %02x (should be 7f 45 4c 46)\n",
        eh.e_ident[0], eh.e_ident[1], eh.e_ident[2], eh.e_ident[3]);

    fseek(fp, eh.e_shoff, SEEK_SET);
    Elf32_Shdr* sh_table = malloc(sizeof(Elf32_Shdr) * eh.e_shnum);
    // ret = fread(sh_table, eh.e_shnum, sizeof(Elf32_Shdr), fp);
    ret = fread(sh_table, sizeof(Elf32_Shdr), eh.e_shnum, fp);
    if (ret != eh.e_shnum) {
        printf("[ftrace] fread section header FAIL! (ret=%lu, expect=%u)\n", ret, eh.e_shnum);
        free(sh_table);
        fclose(fp);
        return;
    }

    int symtab_idx = -1, strtab_idx = -1;
    for (int i = 0; i < eh.e_shnum; ++i) {
        if (sh_table[i].sh_type == SHT_SYMTAB) symtab_idx = i;
        if (sh_table[i].sh_type == SHT_STRTAB && strtab_idx == -1) strtab_idx = i;
    }
    if (symtab_idx == -1) {
        printf("[ftrace] NO symtab found!\n");
        free(sh_table);
        fclose(fp);
        return;
    }
    if (strtab_idx == -1) {
        printf("[ftrace] NO strtab found! (maybe use sh_table[symtab_idx].sh_link: %u)\n", sh_table[symtab_idx].sh_link);
        free(sh_table);
        fclose(fp);
        return;
    }

    char* strtab = malloc(sh_table[strtab_idx].sh_size);
    fseek(fp, sh_table[strtab_idx].sh_offset, SEEK_SET);
    ret = fread(strtab, 1, sh_table[strtab_idx].sh_size, fp);
    if (ret != sh_table[strtab_idx].sh_size) {
        printf("[ftrace] fread strtab FAIL! (ret=%lu, expect=%u)\n", ret, (unsigned)sh_table[strtab_idx].sh_size);
        free(sh_table);
        free(strtab);
        fclose(fp);
        return;
    }

    size_t sym_count = sh_table[symtab_idx].sh_size / sizeof(Elf32_Sym);
    Elf32_Sym* symtab = malloc(sym_count * sizeof(Elf32_Sym));
    fseek(fp, sh_table[symtab_idx].sh_offset, SEEK_SET);
    ret = fread(symtab, sizeof(Elf32_Sym), sym_count, fp);
    if (ret != sym_count) {
        printf("[ftrace] fread symtab FAIL! (ret=%lu, expect=%zu)\n", ret, sym_count);
        free(sh_table);
        free(strtab);
        free(symtab);
        fclose(fp);
        return;
    }

    for (size_t i = 0; i < sym_count; ++i) {
        unsigned char type = ELF32_ST_TYPE(symtab[i].st_info);
        if (type == STT_FUNC && symtab[i].st_value != 0) {
            funcs[func_cnt].addr = symtab[i].st_value;
            funcs[func_cnt].size = symtab[i].st_size; // 新增
            strncpy(funcs[func_cnt].name, strtab + symtab[i].st_name, 127);
            func_cnt++;
            if (func_cnt >= FTRACE_MAX_FUNC) break;
        }
    }

    // printf("---- ELF符号表解析结果 ----\n");
    // for (int i = 0; i < func_cnt; ++i) {
    //     printf("FUNC %d: name='%s' addr=0x%08x size=0x%x\n", i, funcs[i].name, funcs[i].addr, funcs[i].size);
    // }
    // printf("[ftrace] 符号总数: %d\n", func_cnt);
    free(sh_table);
    free(strtab);
    free(symtab);
    fclose(fp);
}

const char* find_func_name(uint32_t addr) {
    for (int i = 0; i < func_cnt; ++i) {
        // 若符号有size且目标地址在区间内，则认为是该函数
        if (funcs[i].size > 0) {
            if (addr >= funcs[i].addr && addr < funcs[i].addr + funcs[i].size)
                return funcs[i].name;
        } else { // 没有size的情况下，依然做等值判断
            if (addr == funcs[i].addr)
                return funcs[i].name;
        }
    }
    return "";
}

// -- ftrace记录与输出 --
void ftrace_record(uint32_t pc, uint32_t target_addr, const char *type, const char *name) {
  if (ftrace_cnt < FTRACE_BUF_SIZE) {
    ftrace_buf[ftrace_cnt].pc = pc;
    ftrace_buf[ftrace_cnt].func_addr = target_addr;
    strncpy(ftrace_buf[ftrace_cnt].type, type, 7);
    strncpy(ftrace_buf[ftrace_cnt].name, name ? name : "", 127);
    ftrace_cnt++;
  }
}

// void ftrace_output(void) {
//   printf("\n=== Function Trace Log (ftrace) ===\n");
//   for(int i = 0; i < ftrace_cnt; ++i) {
//     if (strcmp(ftrace_buf[i].type, "call") == 0)
//       printf("0x%08x: call [%s@0x%08x]\n", ftrace_buf[i].pc, ftrace_buf[i].name, ftrace_buf[i].func_addr);
//     else
//     //   printf("0x%08x: ret [%s]\n", ftrace_buf[i].pc, ftrace_buf[i].name);
//     printf("0x%08x: ret [%s@0x%08x]\n", ftrace_buf[i].pc, ftrace_buf[i].name, ftrace_buf[i].func_addr);
//   }
//   printf("=== End of ftrace ===\n");
// }

void ftrace_output(void) {
  int indent = 0;
  printf("=== Function Trace Log (ftrace) ===\n");
  for (int i = 0; i < ftrace_cnt; ++i) {
    if (strcmp(ftrace_buf[i].type, "ret") == 0) {
      if (indent > 0) indent--;
    }
    printf("0x%08x: ", ftrace_buf[i].pc);
    for (int k = 0; k < indent * 6; ++k) putchar(' ');
    printf("%s [%s@0x%08x] (indent=%d)\n", ftrace_buf[i].type, ftrace_buf[i].name, ftrace_buf[i].func_addr, indent);
    if (strcmp(ftrace_buf[i].type, "call") == 0) {
      indent++;
    }
  }
  printf("=== End of ftrace ===\n");
  if (indent != 0) {
  printf("WARNING: call/ret未配对，final indent=%d\n", indent);
  }
}

// void ftrace_step(uint32_t pc, uint32_t instr, uint32_t reg_ra) {
//     uint32_t opcode = instr & 0x7f;
//     if (opcode == 0x6f) { // JAL格式
//         int32_t imm =
//             ((instr >> 21) & 0x3ff) << 1 |
//             ((instr >> 20) & 0x1) << 11 |
//             ((instr >> 12) & 0xff) << 12 |
//             ((instr >> 31) & 0x1) << 20;
//         if (imm & (1 << 20)) imm |= 0xfff00000;
//         uint32_t target = pc + imm;
//         ftrace_record(pc, target, "call", find_func_name(target));
//     } else if (opcode == 0x67) { // JALR格式
//         uint32_t rd = (instr >> 7) & 0x1f;
//         uint32_t rs1 = (instr >> 15) & 0x1f;
//         int32_t imm = ((int32_t)instr) >> 20;
//         if (rd == 0 && rs1 == 1 && imm == 0) {
//             ftrace_record(pc, reg_ra, "ret", find_func_name(reg_ra));
//         }
//     }
// }

void ftrace_step(uint32_t pc, uint32_t instr, uint32_t reg_ra, uint32_t rs1_val) {
    uint32_t opcode = instr & 0x7f;
    if (opcode == 0x6f) { // JAL格式，直接call
        int32_t imm =
            ((instr >> 21) & 0x3ff) << 1 |
            ((instr >> 20) & 0x1) << 11 |
            ((instr >> 12) & 0xff) << 12 |
            ((instr >> 31) & 0x1) << 20;
        if (imm & (1 << 20)) imm |= 0xfff00000;
        uint32_t target = pc + imm;
        ftrace_record(pc, target, "call", find_func_name(target));
    } else if (opcode == 0x67) { // JALR格式（可用于指针call和ret）
        uint32_t rd = (instr >> 7) & 0x1f;
        uint32_t rs1 = (instr >> 15) & 0x1f;
        int32_t imm = ((int32_t)instr) >> 20;
        if (rd == 0 && rs1 == 1 && imm == 0) {
            // ret
            ftrace_record(pc, reg_ra, "ret", find_func_name(reg_ra));
        } else if (rd == 1) {
            // “函数指针”call，目标地址 = rs1寄存器的值 + imm
            uint32_t target = rs1_val + imm;
            ftrace_record(pc, target, "call", find_func_name(target));
        }
    }
}
