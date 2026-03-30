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

#include <cpu/cpu.h>
#include <cpu/decode.h>
#include <cpu/difftest.h>
#include <locale.h>

#include <debug.h>
#include <ftrace.h>  //添加ftrace

// extern void timer_tick_in_mainloop(); // 尝试修补timer_uptime
/* The assembly code of instructions executed is only output to the screen
 * when the number of instructions executed is less than this value.
 * This is useful when you use the `si' command.
 * You can modify this value as you want.
 */
#define MAX_INST_TO_PRINT 10        // 最大打印指令数 防止刷屏


#ifdef CONFIG_ITRINGBUF

#define ITRACE_BUF_SIZE 16
typedef struct {    //回环指令
  char buf[128];
  vaddr_t pc;
} itrace_t;

static itrace_t iringbuf [ITRACE_BUF_SIZE];
static int iringbuf_pos = 0;
static bool iringbuf_full = false;

void record_iringbuf(const Decode *s) {
  snprintf(iringbuf[iringbuf_pos].buf, sizeof(iringbuf[iringbuf_pos].buf), "%s", s->logbuf);
  iringbuf[iringbuf_pos].pc = s->pc;
  iringbuf_pos++;
  if (iringbuf_pos >= ITRACE_BUF_SIZE) {
    iringbuf_pos = 0;
    iringbuf_full = true;
  }
}

void print_iringbuf(int err_pos) {   // err_pos: 当前坏指令在ringbuf中的位置
  int n = iringbuf_full ? ITRACE_BUF_SIZE : iringbuf_pos;
  int start = iringbuf_full ? iringbuf_pos : 0;
  for (int i = 0; i < n; i++) {
    int p = (start + i) % ITRACE_BUF_SIZE;
    if (p == err_pos) printf("--> ");
    else printf("    ");
    printf("%s\n", iringbuf[p].buf);
  }
  printf("\n");
  // int n = iringbuf_full ? ITRACE_BUF_SIZE : iringbuf_pos;
  // int start = iringbuf_full ? iringbuf_pos : 0;
  // for (int i = 0; i < n; i++) {
  //   int p = (start + i) % ITRACE_BUF_SIZE;
  //   // --> 标记当前指令
  //   if (p == err_pos) printf("--> ");
  //   else printf("    ");
  //   printf("%s\n", iringbuf[p].buf);
  // }
  // printf("----\n");
}
#endif


CPU_state cpu = {};
uint64_t g_nr_guest_inst = 0;
static uint64_t g_timer = 0; // unit: us
static bool g_print_step = false;

void device_update();

static void trace_and_difftest(Decode *_this, vaddr_t dnpc) {  //追踪与差分测试
#ifdef CONFIG_ITRACE_COND
  if (ITRACE_COND) { log_write("%s\n", _this->logbuf); }
#endif
  if (g_print_step) { IFDEF(CONFIG_ITRACE, puts(_this->logbuf)); }
  IFDEF(CONFIG_DIFFTEST, difftest_step(_this->pc, dnpc));
#ifdef CONFIG_WATCHPOINT   //选择是否开启监视点功能
  if (scan_watchpoint_change()) {
    nemu_state.state = NEMU_STOP; // 如果监视点触发，则暂停NEMU
  }
#endif
}

static void exec_once(Decode *s, vaddr_t pc) {
  s->pc = pc;
  s->snpc = pc;
  isa_exec_once(s);        //调用体系结构相关的执行函数（解码、执行一条指令）
  cpu.pc = s->dnpc;        //更新CPU的程序计数器

#ifdef CONFIG_FTRACE
  if(((s->isa.inst) & 0x7f) == 0x67) {
    ftrace_step(s->pc, s->isa.inst, cpu.gpr[1], cpu.gpr[s->jalr_rs1_idx]);
  } else {
    ftrace_step(s->pc, s->isa.inst, cpu.gpr[1], 0);
  }
#endif

#ifdef CONFIG_ITRACE
#ifdef CONFIG_ITRINGBUF
  record_iringbuf(s);     //添加iringbuf
#endif
  char *p = s->logbuf;
  p += snprintf(p, sizeof(s->logbuf), FMT_WORD ":", s->pc);
  int ilen = s->snpc - s->pc;
  int i;
  uint8_t *inst = (uint8_t *)&s->isa.inst;
#ifdef CONFIG_ISA_x86
  for (i = 0; i < ilen; i ++) {
#else
  for (i = ilen - 1; i >= 0; i --) {
#endif
    p += snprintf(p, 4, " %02x", inst[i]);
  }
  int ilen_max = MUXDEF(CONFIG_ISA_x86, 8, 4);
  int space_len = ilen_max - ilen;
  if (space_len < 0) space_len = 0;
  space_len = space_len * 3 + 1;
  memset(p, ' ', space_len);           // 填充指令反汇编与机器码之间的空格 void *memset(void *s, int c, size_t n);
  p += space_len;

  void disassemble(char *str, int size, uint64_t pc, uint8_t *code, int nbyte);
  disassemble(p, s->logbuf + sizeof(s->logbuf) - p,
      MUXDEF(CONFIG_ISA_x86, s->snpc, s->pc), (uint8_t *)&s->isa.inst, ilen);
#endif
}

static void execute(uint64_t n) {
  Decode s;
  for (;n > 0; n --) {
    exec_once(&s, cpu.pc);
    // record_iringbuf(&s);          //添加iringbuf
    g_nr_guest_inst ++;
    // timer_tick_in_mainloop();  //尝试修补timer_uptime
    trace_and_difftest(&s, cpu.pc);
    if (nemu_state.state != NEMU_RUNNING) break;    //如果仿真器状态变化则退出（如果遇到监视点等）
    IFDEF(CONFIG_DEVICE, device_update());
  }
}

static void statistic() {
  IFNDEF(CONFIG_TARGET_AM, setlocale(LC_NUMERIC, ""));
#define NUMBERIC_FMT MUXDEF(CONFIG_TARGET_AM, "%", "%'") PRIu64
  Log("host time spent = " NUMBERIC_FMT " us", g_timer);
  Log("total guest instructions = " NUMBERIC_FMT, g_nr_guest_inst);
  if (g_timer > 0) Log("simulation frequency = " NUMBERIC_FMT " inst/s", g_nr_guest_inst * 1000000 / g_timer);
  else Log("Finish running in less than 1 us and can not calculate the simulation frequency");
}

//断言失败报告，显示寄存器状态和运行统计信息
void assert_fail_msg() {
#ifdef CONFIG_ITRINGBUF
  print_iringbuf((iringbuf_pos + ITRACE_BUF_SIZE - 1) % ITRACE_BUF_SIZE);  //添加iringbuf
#endif
  isa_reg_display();
  statistic();
}

/* Simulate how the CPU works. */
void cpu_exec(uint64_t n) {
  g_print_step = (n < MAX_INST_TO_PRINT);
  switch (nemu_state.state) {
    case NEMU_END: case NEMU_ABORT: case NEMU_QUIT:
      printf("Program execution has ended. To restart the program, exit NEMU and run again.\n");
      return;
    default: nemu_state.state = NEMU_RUNNING;
  }

  uint64_t timer_start = get_time();

  execute(n);

  uint64_t timer_end = get_time();
  g_timer += timer_end - timer_start;  // 统计CPU执行时间

  switch (nemu_state.state) {
    case NEMU_RUNNING: nemu_state.state = NEMU_STOP; break;

    case NEMU_END: case NEMU_ABORT:
#ifdef CONFIG_FTRACE
      ftrace_output();  //添加ftrace
#endif
      Log("nemu: %s at pc = " FMT_WORD,
          (nemu_state.state == NEMU_ABORT ? ANSI_FMT("ABORT", ANSI_FG_RED) :
           (nemu_state.halt_ret == 0 ? ANSI_FMT("HIT GOOD TRAP", ANSI_FG_GREEN) :
            ANSI_FMT("HIT BAD TRAP", ANSI_FG_RED))),
          nemu_state.halt_pc);
      // fall through
    case NEMU_QUIT: statistic();
  }
}
