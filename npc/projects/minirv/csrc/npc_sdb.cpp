#include "npc_sdb.h"
#include "npc_dpi.h"
#include "Vtop.h"
#include <cstdio>
#include "itrace.h"
#include "disasm.h"
#include <cstring>
#include <cstdlib>

#include "expr_eval.h"
#include "ftrace.h"

extern bool npc_trap_finish;
volatile int sdb_quit_flag = 0;

static const char* reg_names[32] = {
    "zero", "ra", "sp", "gp", "tp", 
    "t0", "t1", "t2", 
    "s0", "s1", 
    "a0", "a1", "a2", "a3", "a4", "a5", "a6", "a7",
    "s2", "s3", "s4", "s5", "s6", "s7", "s8", "s9", "s10", "s11",
    "t3", "t4", "t5", "t6"
};

static void print_gprs(Vtop* top) {
    uint32_t gpr[32];
    npc_dpi_get_gpr(gpr);
    for (int i = 0; i < 32; i++) {
        printf("x%-2d (%-4s) = 0x%08x%s", i, reg_names[i], gpr[i], (i % 4 == 3) ? "\n" : "  ");
    }
    printf("pc = 0x%08x\n", top->pc);
}

// ========== WATCHPOINT: 单链表实现 ==========
typedef struct WatchPoint {
    int NO;
    char expr[128];
    uint32_t last_val;
    struct WatchPoint* next;
} WatchPoint;

static WatchPoint *wp_head = NULL, *wp_freelist = NULL;
static int wp_total = 0;

// 分配新的监视点结构体，并自动编号
static WatchPoint* new_wp(const char* expr, uint32_t v) {
    WatchPoint* wp = (WatchPoint*)malloc(sizeof(WatchPoint));
    wp->NO = wp_total++;
    strncpy(wp->expr, expr, sizeof(wp->expr));
    wp->expr[sizeof(wp->expr)-1] = 0;
    wp->last_val = v;
    wp->next = NULL;
    return wp;
}

static int print_watchpoints() {
    printf("Num  Expression           Value\n");
    printf("---  -------------------- ----------\n");
    for (WatchPoint* p = wp_head; p; p = p->next)
        printf("%-4d %-20s 0x%08x\n", p->NO, p->expr, p->last_val);
    return 0;
}


volatile int sdb_should_stop = 0;
// 检查所有监视点
static void check_watchpoints(Vtop* top) {
    for(WatchPoint* p = wp_head; p; p = p->next) {
        bool ok=true;
        uint32_t now = expr_eval(p->expr, &ok, top);
        if(!ok) continue;
        if(now != p->last_val) {
            printf("\033[1;33m监视点命中: #%d %s\n", p->NO, p->expr);
            printf("  old = 0x%08x\n  new = 0x%08x\n", p->last_val, now);
            sdb_should_stop = 1;
            // exit(0); // 可以留给 main 处理退出
            p->last_val = now;   // **只有触发时再更新**
            break;               // 一次只止一个监视点
        }
    }
}

static void scan_mem(uint32_t addr, int n) {
    for(int i = 0; i < n; i++) {
        if(i % 4 == 0)
            printf("\n0x%08x: ", addr + i*4);
        printf("%08x ", npc_dpi_pmem_read(addr + i*4));
    }
    printf("\n");
}

static void single_step(Vtop *top) {
    // 跑一个完整时钟周期
    top->clk = 0; top->eval();

    uint32_t pc = top->pc;
    uint32_t inst = top->debug_inst;
#ifdef CONFIG_FTRACE
    uint32_t gpr[32];
    npc_dpi_get_gpr(gpr);
    uint32_t ra = gpr[1];
    uint32_t rs1 = (inst >> 15) & 0x1f;
    uint32_t rs1_val = gpr[rs1];
    ftrace_step(pc, inst, ra, rs1_val);
#endif

#ifdef CONFIG_ITRACE
    itrace_record(top->pc, top->debug_inst); // 你如果叫别的名字如top->inst请用对应值
#endif

    top->clk = 1; top->eval();
}


static int handler_w(char* arg, Vtop* top) {
    if(!arg) { printf("用法是: w <expr>\n"); return 0; }
    bool ok=true;
    uint32_t v = expr_eval(arg, &ok, top);
    if(!ok) { printf("表达式非法: %s\n", arg); return 0; }
    WatchPoint* wp = new_wp(arg, v);
    wp->next = wp_head; wp_head = wp;
    printf("添加监视点 #%d: %s = 0x%x\n", wp->NO, arg, v);
    return 0;
}

static int handler_d(char* arg, Vtop*) {
    if(!arg) { printf("用法: d <num>\n"); return 0; }
    int idx = atoi(arg);
    WatchPoint **pp = &wp_head, *prev = NULL, *cur = wp_head;
    while(cur) {
        if(cur->NO == idx) {
            printf("删除监视点 #%d: %s\n", cur->NO, cur->expr);
            *pp = cur->next;
            free(cur);
            return 0;
        }
        pp=&cur->next; prev=cur; cur=cur->next;
    }
    printf("没有找到编号为 %d 的监视点\n", idx);
    return 0;
}

static int handler_info(char* arg, Vtop* top) {
    if(!arg) { printf("info r 或 info w\n"); return 0; }
    if(strcmp(arg,"r") == 0) { print_gprs(top); return 0; }
    if(strcmp(arg,"w") == 0) { print_watchpoints(); return 0; }
    printf("未知info子命令: %s\n", arg); return 0;
}

static int handler_c(char*, Vtop* top) {
    int cycle = 0;
    sdb_should_stop = 0;
    while(!npc_trap_finish) {

        single_step(top);             // 只执行
        check_watchpoints(top);       // 再check一次
        if(sdb_should_stop) break;
        cycle++;

        //debug
        // printf("sdb_should_stop:%d\n", sdb_should_stop);
        // 如需要，也可加一个死循环保护
        // if(cycle > MAX_CYCLE) break;
    }
    if (npc_trap_finish) {
        if (top->reg_a0 == 0) {
            printf("\033[1;32mHIT GOOD TRAP\033[0m at pc = 0x%08x\n", top->pc);
        } else {
            printf("\033[1;31mHIT BAD TRAP\033[0m at pc = 0x%08x, code = 0x%x\n", top->pc, top->reg_a0);
        }
        printf("[SDB] c命令：遇到trap，运行停止 (cycle=%d)\n", cycle);
        print_gprs(top);
        // exit(0);
        sdb_quit_flag = 1;
        return 0;
    }
    else if (sdb_should_stop){
        printf("[SDB] 监视点\n");
        return 0;
    }
    print_gprs(top);
    return 0;
}


static int handler_help(char* /*args*/, Vtop* /*top*/) {
    printf(
        "help        显示本帮助信息\n"
        "si [n]      单步执行n拍（缺省为1）\n"
        "p <expr>    计算表达式\n"
        "w <expr>    添加监视点\n"
        "info r/w    打印寄存器/监视点信息\n"
        "x n addr    打印n个word内存\n"
        "c           继续执行直到遇到trap\n"
        "q           退出\n"
    );
    return 0;
}

static int handler_q(char*, Vtop*) { 
    // exit(0); 
    sdb_quit_flag = 1;
    return 0; 
}
static int handler_p(char* arg, Vtop* top) { 
    if(!arg) { printf("用法是: p <expr>\n"); return 0; }
    bool ok=true;
    // fprintf(stderr, "DEBUG: expr_eval called, input = %s\n", arg);
    fflush(stderr);
    uint32_t val=expr_eval(arg, &ok, top);
    if(ok) printf("%s = 0x%x (%u)\n", arg, val, val);
    else printf("表达式不合法: %s\n", arg); 
    return 0;
}

static int handler_si(char* arg, Vtop* top) {
    int n = 1;
    if(arg) sscanf(arg, "%d", &n);
    sdb_should_stop = 0;
    while(n--) {
        single_step(top);              // 1. 先执行
        check_watchpoints(top);        // 2. 执行后只检测一次
        if(sdb_should_stop) break;
    }
    print_gprs(top);
    return 0;
}

static int handler_x(char* arg, Vtop* top) {
    // int n = 0; unsigned addr = 0;
    // if(arg) sscanf(arg, "%d %x", &n, &addr);
    // scan_mem(addr, n);
    // return 0;
    int n=0; char addr_expr[128]={};
    if(arg) sscanf(arg, "%d %127s", &n, addr_expr);
    if(n<=0) { printf("用法: x n addr(expr)\n"); return 0; }
    bool ok=true; uint32_t addr=expr_eval(addr_expr, &ok, top);
    if(!ok) { printf("非法地址表达式: %s\n", addr_expr); return 0; }
    scan_mem(addr, n); return 0;
}

typedef int (*cmd_handler_t)(char*, Vtop*);
struct cmd_entry { const char* name; cmd_handler_t handler; };

static const cmd_entry cmd_table[] = {
    {"help", handler_help},
    {"q", handler_q},
    {"p", handler_p},
    {"si", handler_si},
    {"x", handler_x},
    {"c", handler_c},
    {"info", handler_info},
    {"w", handler_w},
    {"d", handler_d},
    // 扩展：可加"w", "b", "trace"等命令
};

#define NR_CMD (sizeof(cmd_table)/sizeof(cmd_table[0]))

// uint32_t pc=0;

// uint32_t expr_pc() {
//     return pc;
// }

// void sdb_get_pc(struct Vtop *top) {
//     pc = top->pc;
// }

void sdb_mainloop(Vtop *top) {
    char buf[256];
    while (!sdb_quit_flag) {
        // sdb_get_pc(top);
        printf("(npc-sdb) ");

        if (!fgets(buf, sizeof(buf), stdin)) break;
        char* cmd = strtok(buf, " \n");
        char* arg = strtok(NULL, "\n");
        if(!cmd) continue;
        bool found = false;
        for (unsigned i = 0; i < NR_CMD; ++i) {
            if (strcmp(cmd, cmd_table[i].name) == 0) {
                cmd_table[i].handler(arg, top);
                found = true;
                break;
            }
        }
        if(!found) {
            printf("Unknown command: %s (试试help)\n", cmd);
        }
    }
}
