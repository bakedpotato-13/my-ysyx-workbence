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


#include <isa.h>
#include <cpu/cpu.h>
#include <readline/readline.h>
#include <readline/history.h>
#include <memory/paddr.h>
#include "sdb.h"


static int is_batch_mode = false;

void init_regex();
void init_wp_pool();

/* We use the `readline' library to provide more flexibility to read from stdin. */
static char* rl_gets() {           //实现整行读入
  static char *line_read = NULL;

  if (line_read) {
    free(line_read);
    line_read = NULL;
  }

  line_read = readline("(nemu) ");

  if (line_read && *line_read) {
    add_history(line_read);
  }

  return line_read;
}

static void batch_test_expr() {
  FILE *fp = fopen("/home/miller/Desktop/ysyx-workbench/nemu/tools/gen-expr/input", "r");
  if (!fp) {
    printf("No input file, skip auto expr test.\n");
    return;
  }
  char buf[65536];
    int line = 0, pass = 0;
  while (fgets(buf, sizeof(buf), fp)) {
    unsigned std_ans;
    char exp[65536];
    if (sscanf(buf, "%u %[^\n]", &std_ans, exp) != 2) continue;
    bool success = true;
    word_t my_ans = expr(exp, &success);
    if (!success) {
      printf("Line %d: expr failed! exp=%s\n", line+1, exp);
    } else if (my_ans != std_ans) {
      printf("Line %d: mismatch! std=%u mine=%u exp=%s\n", line+1, std_ans, my_ans, exp);
    } else {
      pass++;
    }
    line++;
  }
  // printf("[expr auto test] Pass %d / %d\n", pass, line);
  printf("pass:%d all:%d\n", pass, line);
  fclose(fp);
}

static int cmd_c(char *args) {
  cpu_exec(-1);
  return 0;
}


static int cmd_q(char *args) {

  //exit(0);   
  nemu_state.state = NEMU_QUIT; 
  return -1;
  //return 0;
}

static int cmd_help(char *args);
static int cmd_si(char *args);
static int cmd_info(char *args);
static int cmd_x(char *args);
static int cmd_p(char *args);
static int cmd_w(char *args);
static int cmd_d(char *args);
static int cmd_ext(char *args);


static struct {
  const char *name;
  const char *description;
  int (*handler) (char *);
} cmd_table [] = {
  { "help", "Display information about all supported commands", cmd_help },
  { "c", "Continue the execution of the program", cmd_c },
  { "q", "Exit NEMU", cmd_q },
  { "si", "单步执行 N 条指令，缺省为1", cmd_si },
  { "info", "打印寄存器/监视点状态(info r打印寄存器, info w打印监视点) ", cmd_info},
  { "x", "扫描内存: x N EXPR", cmd_x},
  { "p", "表达式求值/测试表达式分词", cmd_p},
  { "w", "设置监视点: w EXPR", cmd_w},
  { "d", "删除监视点: d N", cmd_d},
  { "ext", "表达式测试: ext", cmd_ext },
  /* TODO: Add more commands */

};

#define NR_CMD ARRLEN(cmd_table)

static int cmd_ext(char *args) {
  batch_test_expr();
  return 0;
}
static int cmd_help(char *args) {
  /* extract the first argument */
  char *arg = strtok(NULL, " ");
  int i;

  if (arg == NULL) {
    /* no argument given */
    for (i = 0; i < NR_CMD; i ++) {
      printf("%s - %s\n", cmd_table[i].name, cmd_table[i].description);
    }
  }
  else {
    for (i = 0; i < NR_CMD; i ++) {
      if (strcmp(arg, cmd_table[i].name) == 0) {
        printf("%s - %s\n", cmd_table[i].name, cmd_table[i].description);
        return 0;
      }
    }
    printf("Unknown command '%s'\n", arg);
  }
  return 0;
}

static int cmd_si(char *args) {
  int N = 1; 
  if (args != NULL) sscanf(args, "%d", &N);
  cpu_exec(N);
  return 0;
}

// info w 时
static int cmd_info(char *args) {
  if(args == NULL) {
    printf("用法: info r 或 info w\n");
    return 0;
  }
  if (strcmp(args, "r") == 0 ) {
    isa_reg_display();
  } else if (strcmp(args, "w") == 0) {
    list_watchpoints();
  } else {
    printf("未知参数: %s\n", args);
  }
  return 0;
}


// static int cmd_info(char *args) {
//   if(args == NULL) {
//     printf("用法: info r 或 info w\n");
//     return 0;
//   }
//   if (strcmp(args, "r") == 0 ) {
//     isa_reg_display();
//   } else if (strcmp(args, "w") == 0) {
//     printf("暂时未实现\n");
//   } else {
//     printf("未知参数: %s\n", args);
//   }
//   return 0;
// }

static int cmd_x(char *args) {
  int n = 0;
  word_t addr = 0;
  
  if (args == NULL) {
    printf("用法: x N EXPR\n");
    return 0;
  }

  char *N_str = strtok(args, " ");
  char *EXPR_str = strtok(NULL, " ");

  if (N_str == NULL || EXPR_str ==NULL) {
    printf("格式错误，示例：x 10 0x80000000\n 或 x 10 $esp+4\n");
    return 0;
  }

  sscanf(N_str, "%d", &n);

  // // 支持十六进制表达式
  // sscanf(EXPR_str, "%i", &addr); // 自动识别十进制和0x开头十六进制 前面的实现

  bool success = true;
  addr = expr(EXPR_str, &success);
  if (!success) {
    printf("表达式求值失败，请检查输入！\n");
    return 0;
  }

  // 按word_t（通常4字节）读出n个单元
  for(int i = 0; i < n; i++) {
    if (i % 4 == 0)
      printf("0x%08x: ", addr + i * 4);

    word_t data = paddr_read(addr + i * 4, 4); // 读4字节
    printf("0x%08x ", data);
    if ((i + 1) % 4 == 0)
      printf("\n");
  }
  if (n % 4 != 0) printf("\n");

  return 0;

}

static int cmd_p(char *args) {
  bool success = true;
  word_t result = expr(args, &success);
  if (success) {
    // (未完成求值时只输出分词结果，已经在expr.c打印过token了)
    //printf("结果：%u\n", result); //只实现了计算整数,也就是只保留了整数结果
    printf("结果:0x%08x\n", result);
  } else {
    printf("表达式识别/分词失败，请检查输入！\n");
  }
  return 0;
}

static int cmd_w(char *args) {
  if (!args || strlen(args)==0) {
    printf("用法: w EXPR\n");
    return 0;
  }
  add_watchpoint(args);
  return 0;
}


static int cmd_d(char *args) {
  if (!args) {
    printf("用法: d N\n");
    return 0;
  }
  int no = 0;
  sscanf(args, "%d", &no);
  delete_watchpoint(no);
  return 0;
}

void sdb_set_batch_mode() {
  is_batch_mode = true;
}

void sdb_mainloop() {
  if (is_batch_mode) {
    printf("进入批处理模式\n");
    cmd_c(NULL);
    return;
  }

  for (char *str; (str = rl_gets()) != NULL; ) {
    char *str_end = str + strlen(str); //用来判断有没有参数

    /* extract the first token as the command */
    char *cmd = strtok(str, " ");
    if (cmd == NULL) { continue; }
    
    /* treat the remaining string as the arguments,
     * which may need further parsing
     */
    char *args = cmd + strlen(cmd) + 1;
    if (args >= str_end) {
      args = NULL;
    }

#ifdef CONFIG_DEVICE
    extern void sdl_clear_event_queue();
    sdl_clear_event_queue();
#endif
    //查表调用命令
    int i;
    for (i = 0; i < NR_CMD; i ++) {
      if (strcmp(cmd, cmd_table[i].name) == 0) {         //int strcmp(const char *s1, const char *s2)
        if (cmd_table[i].handler(args) < 0) { return; }  

        break;
      }
    }

    if (i == NR_CMD) { printf("Unknown command '%s'\n", cmd); }
  }
}

void init_sdb() {
  /* Compile the regular expressions. */
  init_regex();

  /* Initialize the watchpoint pool. */
  init_wp_pool();
}

