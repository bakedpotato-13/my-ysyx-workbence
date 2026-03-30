/***************************************************************************************
* Copyright (c) 2014-2024 Zihao Yu, Nanjing University
*
* NEMU is licensed under Mulan PSL v2.
* You can use this software according to the terms and conditions of the Mulan PSL v2.
* You may obtain a copy of Mulan PSL v2 at:
*          http://license.coscl.org.cn/MulanPSL2
*
* THIS SOFTWARE IS PROVIDED ON AN "AS IS" BASIS, WITHOUT WARRANTIES OF ANY KIND,
* EITHER EXPRESS OR IMPLIED, INCLUDING BUT NOT LIMITED TO NON-INFRINGEMENT,
* MERCHANTABILITY OR FIT FOR A PARTICULAR PURPOSE.
*
* See the Mulan PSL v2 for more details.
***************************************************************************************/

#include "local-include/reg.h"
#include <cpu/cpu.h>
#include <cpu/ifetch.h>
#include <cpu/decode.h>

#define R(i) gpr(i)
#define Mr vaddr_read
#define Mw vaddr_write

enum {
  TYPE_I, TYPE_U, TYPE_S,
  //添加类型
  TYPE_J, TYPE_B, TYPE_R,               
  TYPE_N, // none
};

#define src1R() do { *src1 = R(rs1); } while (0)
#define src2R() do { *src2 = R(rs2); } while (0)
#define immI() do { *imm = SEXT(BITS(i, 31, 20), 12); } while(0)
#define immU() do { *imm = SEXT(BITS(i, 31, 12), 20) << 12; } while(0)
// #define immS() do { *imm = (SEXT(BITS(i, 31, 25), 7) << 5) | BITS(i, 11, 7); } while(0) Ai认为这个不合理
#define immS() do { *imm = SEXT((BITS(i, 31, 25) << 5) | BITS(i, 11, 7), 12); } while(0)

//添加新的宏定义

#define offJ() do { \
  *off = SEXT(( \
    ((BITS(i, 31, 31)) << 20) | \
    ((BITS(i, 19, 12)) << 12)  | \
    ((BITS(i, 20, 20)) << 11)  | \
    ((BITS(i, 30, 21)) << 1)), \
    21); \
} while (0)

#define offB() do { \
  *off = SEXT(( \
    ((BITS(i, 31, 31)) << 12) | \
    ((BITS(i, 7, 7))   << 11) | \
    ((BITS(i, 30, 25)) << 5)  | \
    ((BITS(i, 11, 8))  << 1)), \
    13); \
} while (0)

#define sha() do { *sha = BITS(i, 25, 20); } while(0)

//

//用于提取操作数
static void decode_operand(Decode *s, int *rd, word_t *src1, word_t *src2, word_t *imm, word_t *off, word_t *sha, int type) {
  uint32_t i = s->isa.inst;
  int rs1 = BITS(i, 19, 15);   //BITS就是读i 19到15位，最低为是0来计算的定义于macro.h
  int rs2 = BITS(i, 24, 20);
  *rd     = BITS(i, 11, 7);
  switch (type) {
    case TYPE_I: src1R(); sha();    immI(); break;
    case TYPE_U:                   immU(); break;
    case TYPE_S: src1R(); src2R(); immS(); break;

    //继续补充类型
    case TYPE_J: offJ(); break;
    case TYPE_B: src1R(); src2R(); offB(); break;
    case TYPE_R: src1R(); src2R(); break;
    //
    case TYPE_N: break;
    default: panic("unsupported type = %d", type);
  }
}

static int decode_exec(Decode *s) {
  s->dnpc = s->snpc;

#define INSTPAT_INST(s) ((s)->isa.inst)
//如果我要在前面添加off这里也要添加相应的变量
//这里的__VA_ARGS__添加了分号;因此展开后会保证分隔，你多加；也不会有问题
#define INSTPAT_MATCH(s, name, type, ... /* execute body */ ) { \
  int rd = 0; \
  word_t src1 = 0, src2 = 0, imm = 0, off = 0, sha = 0; \
  decode_operand(s, &rd, &src1, &src2, &imm, &off, &sha, concat(TYPE_, type)); \
  __VA_ARGS__ ; \
}

  // 指令模式匹配 后面应该需要我再补充
  INSTPAT_START();
  INSTPAT("??????? ????? ????? ??? ????? 00101 11", auipc  , U, R(rd) = s->pc + imm);
  INSTPAT("??????? ????? ????? 100 ????? 00000 11", lbu    , I, R(rd) = Mr(src1 + imm, 1));
  INSTPAT("??????? ????? ????? 000 ????? 01000 11", sb     , S, Mw(src1 + imm, 1, src2));

  //继续添加指令
  INSTPAT("??????? ????? ????? 000 ????? 00100 11", addi   , I, R(rd) = src1 + imm);
  INSTPAT("??????? ????? ????? ??? ????? 11011 11", jal    , J, R(rd) = s->pc + 4; s->dnpc = s->pc + off);
  INSTPAT("??????? ????? ????? 010 ????? 01000 11", sw     , S, Mw(src1 + imm, 4, src2));
  INSTPAT("??????? ????? ????? 000 ????? 11001 11", jalr   , I, R(rd) = s->pc + 4; s->dnpc = (src1 + imm) & ~1; s->jalr_rs1_idx = BITS(s->isa.inst, 19, 15); s->jalr_target = (src1 + imm) & ~1);
  INSTPAT("??????? ????? ????? 000 ????? 11000 11", beq    , B, if (src1 == src2) s->dnpc = s->pc + off);

  //后面添加的指令进行分类
  //R型
  INSTPAT("0100000 ????? ????? 000 ????? 01100 11", sub    , R, R(rd) = src1 - src2);
  INSTPAT("0000000 ????? ????? 000 ????? 01100 11", add    , R, R(rd) = src1 + src2);
  INSTPAT("0000000 ????? ????? 100 ????? 01100 11", xor    , R, R(rd) = src1 ^ src2);
  INSTPAT("0000000 ????? ????? 011 ????? 01100 11", sltu   , R, R(rd) = (src1 < src2) ? 1 : 0);
  INSTPAT("0000000 ????? ????? 110 ????? 01100 11", or     , R, R(rd) = src1 | src2);
  INSTPAT("0000000 ????? ????? 001 ????? 01100 11", sll    , R, R(rd) = src1 << (src2 & 0x1f));  
  INSTPAT("0000000 ????? ????? 111 ????? 01100 11", and    , R, R(rd) = src1 & src2); 
  INSTPAT("0000001 ????? ????? 000 ????? 01100 11", mul    , R, R(rd) = (int32_t)src1 * (int32_t)src2);
  INSTPAT("0000001 ????? ????? 100 ????? 01100 11", div    , R, if((int32_t)src2 == 0) R(rd) = -1; else if ((int32_t)src1 == INT32_MIN && (int32_t)src2 == -1) R(rd) = INT32_MIN; else R(rd) = (int32_t)src1 / (int32_t)src2); //这里考虑了除数为0时结果为-1, 以及负数最小值被-1整除时溢出
  INSTPAT("0000001 ????? ????? 110 ????? 01100 11", rem    , R, if((int32_t)src2 == 0) R(rd) = (int32_t)src1; else if ((int32_t)src1 == INT32_MIN && (int32_t)src2 == -1) R(rd) = 0; else R(rd) = (int32_t)src1 % (int32_t)src2);
  INSTPAT("0000000 ????? ????? 010 ????? 01100 11", slt    , R, R(rd) = (int32_t)src1 < (int32_t)src2 ? 1 : 0);
  INSTPAT("0000001 ????? ????? 001 ????? 01100 11", mulh   , R, R(rd) = (uint32_t)(((int64_t)(int32_t)src1 * (int64_t)(int32_t)src2) >> 32));  //必须先转int32才能保证0xFFFFFFFF等数被理解为补码负数，直接变成int64会变成正数
  INSTPAT("0000001 ????? ????? 111 ????? 01100 11", remu   , R, if((uint32_t)src2 == 0) R(rd) = (uint32_t)src1; else R(rd) = (uint32_t)src1 % (uint32_t)src2); //mersenne
  INSTPAT("0000001 ????? ????? 101 ????? 01100 11", divu   , R, if((uint32_t)src2 == 0) R(rd) = -1; else R(rd) = (uint32_t)src1 / (uint32_t)src2);             //mersenne
  INSTPAT("0100000 ????? ????? 101 ????? 01100 11", sra    , R, R(rd) = (int32_t)src1 >> (src2 & 0x1f)); //算术右移
  INSTPAT("0000000 ????? ????? 101 ????? 01100 11", srl    , R, R(rd) = src1 >> (src2 & 0x1f)); //逻辑右移
  INSTPAT("0000001 ????? ????? 011 ????? 01100 11", mulhu  , R, R(rd) = ((uint64_t)(uint32_t)src1 * (uint64_t)(uint32_t)src2) >> 32);     //micobench test

  //I型
  INSTPAT("??????? ????? ????? 011 ????? 00100 11", sltiu  , I, R(rd) = (src1 < imm) ? 1 : 0);
  INSTPAT("??????? ????? ????? 010 ????? 00000 11", lw     , I, R(rd) = Mr(src1 + imm, 4));
  INSTPAT("0100000 ????? ????? 101 ????? 00100 11", srai   , I, if((sha & ~0x1f) != 0) INV(s->pc); else R(rd) = (int32_t)src1 >> (sha & 0x1f)); //这个小心一点bit
  INSTPAT("??????? ????? ????? 100 ????? 00100 11", xori   , I, R(rd) = src1 ^ imm);
  INSTPAT("??????? ????? ????? 111 ????? 00100 11", andi   , I, R(rd) = src1 & imm);
  INSTPAT("0000000 ????? ????? 101 ????? 00100 11", srli   , I, if((sha & ~0x1f) != 0) INV(s->pc); else R(rd) = src1 >> (sha & 0x1f));  
  INSTPAT("0000000 ????? ????? 001 ????? 00100 11", slli   , I, if((sha & ~0x1f) != 0) INV(s->pc); else R(rd) = src1 << (sha & 0x1f));  
  INSTPAT("??????? ????? ????? 001 ????? 00000 11", lh     , I, R(rd) = SEXT(Mr(src1 + imm, 2), 16));  
  INSTPAT("??????? ????? ????? 101 ????? 00000 11", lhu    , I, R(rd) = (uint32_t)Mr(src1 + imm, 2));  
  INSTPAT("??????? ????? ????? 000 ????? 00000 11", lb     , I, R(rd) = SEXT(Mr(src1 + imm, 1), 8));  //test coremark
  INSTPAT("??????? ????? ????? 110 ????? 00100 11", ori    , I, R(rd) = src1 | imm);   //test coremark
  INSTPAT("??????? ????? ????? 010 ????? 00100 11", slti   , I, R(rd) = ((int32_t)src1 < (int32_t)imm) ? 1 : 0); //test dhrystone

  //B型
  INSTPAT("??????? ????? ????? 001 ????? 11000 11", bne    , B, if (src1 != src2) s->dnpc = s->pc + off);
  INSTPAT("??????? ????? ????? 101 ????? 11000 11", bge    , B, if ((int32_t)src1 >= (int32_t)src2) s->dnpc = s->pc + off);   
  INSTPAT("??????? ????? ????? 111 ????? 11000 11", bgeu   , B, if (src1 >= src2) s->dnpc = s->pc + off); 
  INSTPAT("??????? ????? ????? 100 ????? 11000 11", blt    , B, if ((int32_t)src1 < (int32_t)src2) s->dnpc = s->pc + off); 
  INSTPAT("??????? ????? ????? 110 ????? 11000 11", bltu   , B, if (src1 < src2) s->dnpc = s->pc + off);

  //S型
  INSTPAT("??????? ????? ????? 001 ????? 01000 11", sh     , S, Mw(src1 + imm, 2, src2));  

  //U型
  INSTPAT("??????? ????? ????? ??? ????? 01101 11", lui    , U, R(rd) = imm);  //前面在生成立即数的时候就已经移位了



  //结束语句
  INSTPAT("0000000 00001 00000 000 00000 11100 11", ebreak , N, NEMUTRAP(s->pc, R(10))); // R(10) is $a0
  INSTPAT("??????? ????? ????? ??? ????? ????? ??", inv    , N, INV(s->pc));  //抛弃非法指令
  INSTPAT_END(); //结束标签

  R(0) = 0; // reset $zero to 0
  // printf("pc=0x%08x, dnpc=0x%08x, inst=0x%08x\n", s->pc, s->dnpc, s->isa.inst); //调试时用的
  return 0;
}

int isa_exec_once(Decode *s) {
  s->isa.inst = inst_fetch(&s->snpc, 4);    // 取指 定义于ifetch.h 然后去addr paddr.c最终定义，从虚拟地址到物理地址，也跟大小端架构有关
  return decode_exec(s);                    // 返回译码后的结果
}
