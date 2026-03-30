// #include "ftrace.h"
// #include <stdio.h>
// #include <stdlib.h>
// #include <string.h>
// #include <elf.h>
// #include <assert.h>

// static FtraceLog ftrace_buf[FTRACE_BUF_SIZE];
// static int ftrace_cnt = 0;

// static FuncSymbol funcs[FTRACE_MAX_FUNC];
// static int func_cnt = 0;

// #ifdef CONFIG_FTRACE
// void ftrace_clear(void) {
//   ftrace_cnt = 0;
//   func_cnt = 0;
//   memset(ftrace_buf, 0, sizeof(ftrace_buf));
//   memset(funcs, 0, sizeof(funcs));
// }

// void elf_load_symbols(const char* path) {
//   if (!path) { printf("[ftrace] elf path is NULL\n"); return; }
//   printf("[ftrace] begin: elf_load_symbols: %s\n", path);

//   FILE* fp = fopen(path, "rb");
//   if (!fp) { printf("[ftrace] fopen FAIL: %s\n", path); return; }

//   Elf32_Ehdr eh;
//   size_t ret = fread(&eh, 1, sizeof(eh), fp);
//   if (ret != sizeof(eh)) {
//     printf("[ftrace] fread ELF header FAIL\n");
//     fclose(fp);
//     return;
//   }

//   if (!(eh.e_ident[0] == 0x7f && eh.e_ident[1] == 'E' && eh.e_ident[2] == 'L' && eh.e_ident[3] == 'F')) {
//     printf("[ftrace] not an ELF file: %s\n", path);
//     fclose(fp);
//     return;
//   }

//   if (eh.e_shoff == 0 || eh.e_shnum == 0) {
//     printf("[ftrace] ELF has no section header table\n");
//     fclose(fp);
//     return;
//   }

//   // read section headers
//   if (fseek(fp, eh.e_shoff, SEEK_SET) != 0) {
//     printf("[ftrace] fseek to shoff fail\n");
//     fclose(fp);
//     return;
//   }

//   Elf32_Shdr* sh_table = (Elf32_Shdr*)malloc(sizeof(Elf32_Shdr) * eh.e_shnum);
//   assert(sh_table);

//   ret = fread(sh_table, sizeof(Elf32_Shdr), eh.e_shnum, fp);
//   if (ret != eh.e_shnum) {
//     printf("[ftrace] fread section headers FAIL\n");
//     free(sh_table);
//     fclose(fp);
//     return;
//   }

//   int symtab_idx = -1;
//   for (int i = 0; i < (int)eh.e_shnum; i++) {
//     if (sh_table[i].sh_type == SHT_SYMTAB) { symtab_idx = i; break; }
//   }
//   if (symtab_idx < 0) {
//     printf("[ftrace] NO SHT_SYMTAB found in %s\n", path);
//     free(sh_table);
//     fclose(fp);
//     return;
//   }

//   int strtab_idx = (int)sh_table[symtab_idx].sh_link; // IMPORTANT
//   if (strtab_idx < 0 || strtab_idx >= (int)eh.e_shnum) {
//     printf("[ftrace] symtab sh_link invalid: %d\n", strtab_idx);
//     free(sh_table);
//     fclose(fp);
//     return;
//   }

//   // read strtab
//   char* strtab = (char*)malloc(sh_table[strtab_idx].sh_size);
//   assert(strtab);

//   fseek(fp, sh_table[strtab_idx].sh_offset, SEEK_SET);
//   ret = fread(strtab, 1, sh_table[strtab_idx].sh_size, fp);
//   if (ret != sh_table[strtab_idx].sh_size) {
//     printf("[ftrace] fread strtab FAIL\n");
//     free(sh_table);
//     free(strtab);
//     fclose(fp);
//     return;
//   }

//   // read symtab
//   size_t sym_count = sh_table[symtab_idx].sh_size / sizeof(Elf32_Sym);
//   Elf32_Sym* symtab = (Elf32_Sym*)malloc(sym_count * sizeof(Elf32_Sym));
//   assert(symtab);

//   fseek(fp, sh_table[symtab_idx].sh_offset, SEEK_SET);
//   ret = fread(symtab, sizeof(Elf32_Sym), sym_count, fp);
//   if (ret != sym_count) {
//     printf("[ftrace] fread symtab FAIL\n");
//     free(sh_table);
//     free(strtab);
//     free(symtab);
//     fclose(fp);
//     return;
//   }

//   // fill funcs
//   func_cnt = 0;
//   for (size_t i = 0; i < sym_count; i++) {
//     unsigned char type = ELF32_ST_TYPE(symtab[i].st_info);
//     if (type == STT_FUNC && symtab[i].st_value != 0) {
//       funcs[func_cnt].addr = symtab[i].st_value;
//       funcs[func_cnt].size = symtab[i].st_size;
//       const char* name = (symtab[i].st_name < sh_table[strtab_idx].sh_size) ? (strtab + symtab[i].st_name) : "";
//       strncpy(funcs[func_cnt].name, name, sizeof(funcs[func_cnt].name) - 1);
//       funcs[func_cnt].name[sizeof(funcs[func_cnt].name) - 1] = 0;
//       func_cnt++;
//       if (func_cnt >= FTRACE_MAX_FUNC) break;
//     }
//   }

//   printf("[ftrace] loaded %d functions\n", func_cnt);

//   free(sh_table);
//   free(strtab);
//   free(symtab);
//   fclose(fp);
// }

// const char* find_func_name(uint32_t addr) {
//   for (int i = 0; i < func_cnt; i++) {
//     if (funcs[i].size > 0) {
//       if (addr >= funcs[i].addr && addr < funcs[i].addr + funcs[i].size) return funcs[i].name;
//     } else {
//       if (addr == funcs[i].addr) return funcs[i].name;
//     }
//   }
//   return "";
// }

// void ftrace_record(uint32_t pc, uint32_t target_addr, const char *type, const char *name) {
//   if (ftrace_cnt >= FTRACE_BUF_SIZE) return;
//   ftrace_buf[ftrace_cnt].pc = pc;
//   ftrace_buf[ftrace_cnt].func_addr = target_addr;
//   strncpy(ftrace_buf[ftrace_cnt].type, type, sizeof(ftrace_buf[ftrace_cnt].type) - 1);
//   ftrace_buf[ftrace_cnt].type[sizeof(ftrace_buf[ftrace_cnt].type) - 1] = 0;
//   strncpy(ftrace_buf[ftrace_cnt].name, name ? name : "", sizeof(ftrace_buf[ftrace_cnt].name) - 1);
//   ftrace_buf[ftrace_cnt].name[sizeof(ftrace_buf[ftrace_cnt].name) - 1] = 0;
//   ftrace_cnt++;
// }

// void ftrace_output(void) {
//   int indent = 0;
//   printf("=== Function Trace Log (ftrace) ===\n");
//   for (int i = 0; i < ftrace_cnt; i++) {
//     if (strcmp(ftrace_buf[i].type, "ret") == 0) {
//       if (indent > 0) indent--;
//     }
//     printf("0x%08x: ", ftrace_buf[i].pc);
//     for (int k = 0; k < indent * 2; k++) putchar(' ');
//     printf("%s [%s@0x%08x]\n", ftrace_buf[i].type, ftrace_buf[i].name, ftrace_buf[i].func_addr);

//     if (strcmp(ftrace_buf[i].type, "call") == 0) indent++;
//   }
//   printf("=== End of ftrace ===\n");
//   if (indent != 0) printf("[ftrace] WARNING: call/ret not paired, final indent=%d\n", indent);
// }

// void ftrace_step(uint32_t pc, uint32_t instr, uint32_t reg_ra, uint32_t rs1_val) {
//   uint32_t opcode = instr & 0x7f;

//   if (opcode == 0x6f) { // JAL
//     uint32_t rd = (instr >> 7) & 0x1f;
//     if (rd != 1) return;
//     int32_t imm =
//       ((instr >> 21) & 0x3ff) << 1 |
//       ((instr >> 20) & 0x1) << 11 |
//       ((instr >> 12) & 0xff) << 12 |
//       ((instr >> 31) & 0x1) << 20;
//     if (imm & (1 << 20)) imm |= 0xfff00000;
//     uint32_t target = pc + imm;
//     ftrace_record(pc, target, "call", find_func_name(target));
//   } else if (opcode == 0x67) { // JALR
//     uint32_t rd  = (instr >> 7) & 0x1f;
//     uint32_t rs1 = (instr >> 15) & 0x1f;
//     int32_t imm  = ((int32_t)instr) >> 20;

//     if (rd == 0 && rs1 == 1 && imm == 0) {
//       // ret (jalr x0, x1, 0)
//       ftrace_record(pc, reg_ra, "ret", find_func_name(reg_ra));
//     } else if (rd == 1) {
//       // call via jalr (writes ra)
//       uint32_t target = rs1_val + imm;
//       ftrace_record(pc, target, "call", find_func_name(target));
//     }
//   }
// }

// #else
// void elf_load_symbols(const char* path) { (void)path; }
// const char* find_func_name(uint32_t addr) { (void)addr; return ""; }
// void ftrace_record(uint32_t pc, uint32_t target_addr, const char *type, const char *name) {
//   (void)pc; (void)target_addr; (void)type; (void)name;
// }
// void ftrace_output(void) {}
// void ftrace_step(uint32_t pc, uint32_t instr, uint32_t reg_ra, uint32_t rs1_val) {
//   (void)pc; (void)instr; (void)reg_ra; (void)rs1_val;
// }
// void ftrace_clear(void) {}
// #endif

#include "ftrace.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <elf.h>
#include <assert.h>

static FtraceLog ftrace_buf[FTRACE_BUF_SIZE];
static int ftrace_cnt = 0;

static FuncSymbol funcs[FTRACE_MAX_FUNC];
static int func_cnt = 0;

#ifdef CONFIG_FTRACE

// =======================
// call stack for pairing
// =======================
#ifndef FTRACE_CALLSTACK_SIZE
#define FTRACE_CALLSTACK_SIZE 4096
#endif

static uint32_t call_stack[FTRACE_CALLSTACK_SIZE];
static int call_sp = 0;

static inline void ftrace_push(uint32_t target) {
  if (call_sp < FTRACE_CALLSTACK_SIZE) {
    call_stack[call_sp++] = target;
  }
}

static inline uint32_t ftrace_pop(void) {
  if (call_sp > 0) return call_stack[--call_sp];
  return 0;
}

void ftrace_clear(void) {
  ftrace_cnt = 0;
  func_cnt = 0;
  call_sp = 0;
  memset(ftrace_buf, 0, sizeof(ftrace_buf));
  memset(funcs, 0, sizeof(funcs));
}

void elf_load_symbols(const char* path) {
  if (!path) { printf("[ftrace] elf path is NULL\n"); return; }
  printf("[ftrace] begin: elf_load_symbols: %s\n", path);

  FILE* fp = fopen(path, "rb");
  if (!fp) { printf("[ftrace] fopen FAIL: %s\n", path); return; }

  Elf32_Ehdr eh;
  size_t ret = fread(&eh, 1, sizeof(eh), fp);
  if (ret != sizeof(eh)) {
    printf("[ftrace] fread ELF header FAIL\n");
    fclose(fp);
    return;
  }

  if (!(eh.e_ident[0] == 0x7f && eh.e_ident[1] == 'E' && eh.e_ident[2] == 'L' && eh.e_ident[3] == 'F')) {
    printf("[ftrace] not an ELF file: %s\n", path);
    fclose(fp);
    return;
  }

  if (eh.e_shoff == 0 || eh.e_shnum == 0) {
    printf("[ftrace] ELF has no section header table\n");
    fclose(fp);
    return;
  }

  // read section headers
  if (fseek(fp, eh.e_shoff, SEEK_SET) != 0) {
    printf("[ftrace] fseek to shoff fail\n");
    fclose(fp);
    return;
  }

  Elf32_Shdr* sh_table = (Elf32_Shdr*)malloc(sizeof(Elf32_Shdr) * eh.e_shnum);
  assert(sh_table);

  ret = fread(sh_table, sizeof(Elf32_Shdr), eh.e_shnum, fp);
  if (ret != eh.e_shnum) {
    printf("[ftrace] fread section headers FAIL\n");
    free(sh_table);
    fclose(fp);
    return;
  }

  int symtab_idx = -1;
  for (int i = 0; i < (int)eh.e_shnum; i++) {
    if (sh_table[i].sh_type == SHT_SYMTAB) { symtab_idx = i; break; }
  }
  if (symtab_idx < 0) {
    printf("[ftrace] NO SHT_SYMTAB found in %s\n", path);
    free(sh_table);
    fclose(fp);
    return;
  }

  int strtab_idx = (int)sh_table[symtab_idx].sh_link; // IMPORTANT
  if (strtab_idx < 0 || strtab_idx >= (int)eh.e_shnum) {
    printf("[ftrace] symtab sh_link invalid: %d\n", strtab_idx);
    free(sh_table);
    fclose(fp);
    return;
  }

  // read strtab
  char* strtab = (char*)malloc(sh_table[strtab_idx].sh_size);
  assert(strtab);

  fseek(fp, sh_table[strtab_idx].sh_offset, SEEK_SET);
  ret = fread(strtab, 1, sh_table[strtab_idx].sh_size, fp);
  if (ret != sh_table[strtab_idx].sh_size) {
    printf("[ftrace] fread strtab FAIL\n");
    free(sh_table);
    free(strtab);
    fclose(fp);
    return;
  }

  // read symtab
  size_t sym_count = sh_table[symtab_idx].sh_size / sizeof(Elf32_Sym);
  Elf32_Sym* symtab = (Elf32_Sym*)malloc(sym_count * sizeof(Elf32_Sym));
  assert(symtab);

  fseek(fp, sh_table[symtab_idx].sh_offset, SEEK_SET);
  ret = fread(symtab, sizeof(Elf32_Sym), sym_count, fp);
  if (ret != sym_count) {
    printf("[ftrace] fread symtab FAIL\n");
    free(sh_table);
    free(strtab);
    free(symtab);
    fclose(fp);
    return;
  }

  // fill funcs
  func_cnt = 0;
  for (size_t i = 0; i < sym_count; i++) {
    unsigned char type = ELF32_ST_TYPE(symtab[i].st_info);
    if (type == STT_FUNC && symtab[i].st_value != 0) {
      funcs[func_cnt].addr = symtab[i].st_value;
      funcs[func_cnt].size = symtab[i].st_size;

      const char* name = (symtab[i].st_name < sh_table[strtab_idx].sh_size)
        ? (strtab + symtab[i].st_name)
        : "";

      strncpy(funcs[func_cnt].name, name, sizeof(funcs[func_cnt].name) - 1);
      funcs[func_cnt].name[sizeof(funcs[func_cnt].name) - 1] = 0;

      func_cnt++;
      if (func_cnt >= FTRACE_MAX_FUNC) break;
    }
  }

  printf("[ftrace] loaded %d functions\n", func_cnt);

  free(sh_table);
  free(strtab);
  free(symtab);
  fclose(fp);
}

const char* find_func_name(uint32_t addr) {
  for (int i = 0; i < func_cnt; i++) {
    if (funcs[i].size > 0) {
      if (addr >= funcs[i].addr && addr < funcs[i].addr + funcs[i].size) return funcs[i].name;
    } else {
      if (addr == funcs[i].addr) return funcs[i].name;
    }
  }
  return "";
}

void ftrace_record(uint32_t pc, uint32_t target_addr, const char *type, const char *name) {
  if (ftrace_cnt >= FTRACE_BUF_SIZE) return;
  ftrace_buf[ftrace_cnt].pc = pc;
  ftrace_buf[ftrace_cnt].func_addr = target_addr;

  strncpy(ftrace_buf[ftrace_cnt].type, type, sizeof(ftrace_buf[ftrace_cnt].type) - 1);
  ftrace_buf[ftrace_cnt].type[sizeof(ftrace_buf[ftrace_cnt].type) - 1] = 0;

  strncpy(ftrace_buf[ftrace_cnt].name, name ? name : "", sizeof(ftrace_buf[ftrace_cnt].name) - 1);
  ftrace_buf[ftrace_cnt].name[sizeof(ftrace_buf[ftrace_cnt].name) - 1] = 0;

  ftrace_cnt++;
}

void ftrace_output(void) {
  int indent = 0;
  printf("=== Function Trace Log (ftrace) ===\n");
  for (int i = 0; i < ftrace_cnt; i++) {
    if (strcmp(ftrace_buf[i].type, "ret") == 0) {
      if (indent > 0) indent--;
    }
    printf("0x%08x: ", ftrace_buf[i].pc);
    for (int k = 0; k < indent * 2; k++) putchar(' ');
    printf("%s [%s@0x%08x]\n",
      ftrace_buf[i].type, ftrace_buf[i].name, ftrace_buf[i].func_addr);

    if (strcmp(ftrace_buf[i].type, "call") == 0) indent++;
  }
  printf("=== End of ftrace ===\n");
  if (indent != 0) printf("[ftrace] WARNING: call/ret not paired, final indent=%d\n", indent);
  //debug
  if (call_sp != 0) {
    printf("[ftrace] remaining call stack (top->bottom):\n");
    for (int i = call_sp - 1; i >= 0 && i >= call_sp - 8; i--) {
      printf("  #%d: 0x%08x %s\n", i, call_stack[i], find_func_name(call_stack[i]));
    }
  }
  if (call_sp != 0) printf("[ftrace] WARNING: call stack not empty, call_sp=%d\n", call_sp);
}

void ftrace_step(uint32_t pc, uint32_t instr, uint32_t reg_ra, uint32_t rs1_val) {
  (void)reg_ra;
  uint32_t opcode = instr & 0x7f;

  if (opcode == 0x6f) { // JAL
    uint32_t rd = (instr >> 7) & 0x1f;
    if (rd != 1) return; // only jal ra, imm is a call

    int32_t imm =
      ((instr >> 21) & 0x3ff) << 1 |
      ((instr >> 20) & 0x1) << 11 |
      ((instr >> 12) & 0xff) << 12 |
      ((instr >> 31) & 0x1) << 20;
    if (imm & (1 << 20)) imm |= 0xfff00000;

    uint32_t target = pc + imm;
    ftrace_push(target);
    ftrace_record(pc, target, "call", find_func_name(target));
    return;
  }

  if (opcode == 0x67) { // JALR
    uint32_t rd  = (instr >> 7) & 0x1f;
    uint32_t rs1 = (instr >> 15) & 0x1f;
    int32_t imm  = ((int32_t)instr) >> 20;

    // ret: jalr x0, x1, 0
    if (rd == 0 && rs1 == 1 && imm == 0) {
      uint32_t func_addr = ftrace_pop();
      ftrace_record(pc, func_addr, "ret", find_func_name(func_addr));
      return;
    }

    // call via jalr: jalr x1, rs1, imm
    if (rd == 1) {
      uint32_t target = rs1_val + imm;
      ftrace_push(target);
      ftrace_record(pc, target, "call", find_func_name(target));
      return;
    }
  }
}

#else  // !CONFIG_FTRACE

void elf_load_symbols(const char* path) { (void)path; }
const char* find_func_name(uint32_t addr) { (void)addr; return ""; }
void ftrace_record(uint32_t pc, uint32_t target_addr, const char *type, const char *name) {
  (void)pc; (void)target_addr; (void)type; (void)name;
}
void ftrace_output(void) {}
void ftrace_step(uint32_t pc, uint32_t instr, uint32_t reg_ra, uint32_t rs1_val) {
  (void)pc; (void)instr; (void)reg_ra; (void)rs1_val;
}
void ftrace_clear(void) {}

#endif