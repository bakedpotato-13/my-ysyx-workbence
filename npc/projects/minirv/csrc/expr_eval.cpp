#include "expr_eval.h"
#include "npc_dpi.h"     // 用于npc_dpi_get_gpr/npc_dpi_pmem_read
#include "npc_sdb.h"     // 用来得到pc
#include <regex.h>
#include "Vtop.h"
#include <string.h>
#include <stdio.h>
#include <stdlib.h>
#include <ctype.h>

enum {
  TK_NOTYPE = 256, TK_EQ,
  TK_NUM, TK_HEX, TK_PLUS, TK_MINUS, TK_MUL, TK_DIV,
  TK_LPAREN, TK_RPAREN, TK_REG, TK_NEQ, TK_AND, TK_DEREF,
};

static struct rule {
  const char *regex;
  int token_type;
} rules[] = {
  {" +", TK_NOTYPE},
  {"\\+", TK_PLUS},
  {"==", TK_EQ},
  {"!=", TK_NEQ},
  {"&&", TK_AND},
  {"-", TK_MINUS},
  {"\\*", TK_MUL},
  {"/", TK_DIV},
  {"\\(", TK_LPAREN},
  {"\\)", TK_RPAREN},
  {"0[xX][0-9a-fA-F]+", TK_HEX},       // 必须在数字前面
  {"[0-9]+", TK_NUM},                  // 必须在变量名前面
  {"\\$[a-zA-Z_][a-zA-Z0-9_]*", TK_REG}, // 变量名规则，不能以数字开头
  {"[a-zA-Z_][a-zA-Z0-9_]*", TK_REG},   // 支持裸变量名（如pc，也不能以数字开头）
};

#define NR_REGEX (sizeof(rules) / sizeof(rules[0]))
static regex_t re[NR_REGEX];

typedef struct {
  int type;
  char str[32];
} Token;

static Token tokens[65536] = {};
static int nr_token = 0;

// ========== REG NAME TABLE ==========
static const char* reg_names[32] = {
  "zero", "ra", "sp", "gp", "tp",
  "t0", "t1", "t2", "s0", "s1",
  "a0", "a1", "a2", "a3", "a4", "a5", "a6", "a7",
  "s2", "s3", "s4", "s5", "s6", "s7", "s8", "s9", "s10", "s11",
  "t3", "t4", "t5", "t6"
};

// 获取寄存器的值（兼容$a0/x1/sp等多种写法）：
static uint32_t isa_reg_str2val(const char *str, bool *success, Vtop* top) {
  *success = true;
  uint32_t gpr[32]; npc_dpi_get_gpr(gpr);
  const char *name = str;
  if (name[0] == '$') name++;
  if (strcmp(name, "pc") == 0) return top->pc;
  for (int i = 0; i < 32; ++i)
    if (strcmp(name, reg_names[i]) == 0) return gpr[i];
  // x0、x1 ... x31
  if (name[0] == 'x' && isdigit(name[1])) {
    int idx = atoi(name + 1);
    if (idx >=0 && idx < 32) return gpr[idx];
  }
  *success = false;
  printf("未知寄存器名: %s\n", str);
  return 0;
}
// ========== 读取内存接口 ==========
static uint32_t vaddr_read(uint32_t addr, int len) {
  // 只读32位
  return npc_dpi_pmem_read(addr);
}

// ========== 正则初始化 ==========
static void init_regex() {
  static int inited = 0;
  if (inited) return;
  inited = 1;
  int i;
  char error_msg[128];
  int ret;
  for (i = 0; i < NR_REGEX; i ++) {
    ret = regcomp(&re[i], rules[i].regex, REG_EXTENDED);
    if (ret != 0) {
      regerror(ret, &re[i], error_msg, 128);
      printf("regex compilation failed: %s\n%s\n", error_msg, rules[i].regex);
      exit(1);
    }
  }
}

// ========== 分词 ==========
static bool make_token(const char *e) {
  int position = 0;
  int i;
  regmatch_t pmatch;
  nr_token = 0;
  while (e[position] != '\0') {
    for (i = 0; i < NR_REGEX; i ++) {
      if (regexec(&re[i], e + position, 1, &pmatch, 0) == 0 && pmatch.rm_so == 0) {
        int substr_len = pmatch.rm_eo;
        if (nr_token >= sizeof(tokens) / sizeof(tokens[0])) {
          printf("token个数过多，超出最大容量！\n"); return false;
        }
        switch (rules[i].token_type) {
          case TK_NOTYPE: break;
          default:
            tokens[nr_token].type = rules[i].token_type;
            int cp_len = substr_len > 31 ? 31 : substr_len;
            strncpy(tokens[nr_token].str, e + position, cp_len);
            tokens[nr_token].str[cp_len] = '\0';
            nr_token++;
        }
        position += substr_len;
        break;
      }
    }
    if (i == NR_REGEX) {
      printf("no match at position %d\n%s\n%*s^\n", position, e, position, "");
      return false;
    }
  }
  // printf("DEBUG: 输入表达式: %s\n", e);
  // for (int i = 0; i < nr_token; i++)
  //   printf("token[%d]: type=%d, str=\"%s\"\n", i, tokens[i].type, tokens[i].str);
  // 处理DEREF：一元*
  for (int i = 0; i<nr_token; ++i) {
    if (tokens[i].type == TK_MUL &&
      (i == 0 ||
        tokens[i-1].type == TK_PLUS ||
        tokens[i-1].type == TK_MINUS ||
        tokens[i-1].type == TK_MUL ||
        tokens[i-1].type == TK_DIV ||
        tokens[i-1].type == TK_LPAREN ||
        tokens[i-1].type == TK_EQ ||
        tokens[i-1].type == TK_NEQ ||
        tokens[i-1].type == TK_AND))
      tokens[i].type = TK_DEREF;
  }
  return true;
}

// ========== 表达式递归求值 ==========
static bool check_parentheses(int p, int q) {
  if (tokens[p].type != TK_LPAREN || tokens[q].type != TK_RPAREN) return false;
  int level = 0;
  for (int i = p; i <= q; ++i) {
    if (tokens[i].type == TK_LPAREN) level++;
    else if (tokens[i].type == TK_RPAREN) level--;
    if (level == 0 && i < q) return false;
  }
  return level == 0;
}
static int get_priority(int type) {
  switch(type) {
    case TK_AND:   return 1;
    case TK_EQ: case TK_NEQ: return 2;
    case TK_PLUS: case TK_MINUS: return 3;
    case TK_MUL: case TK_DIV: return 4;
    case TK_DEREF: return 5;
    default: return 10;
  }
}
static int find_main_operator(int p, int q) {
  int min_pri = 100, main_op = -1, level = 0;
  for (int i = p; i <= q; ++i) {
    if (tokens[i].type == TK_LPAREN) level++;
    else if (tokens[i].type == TK_RPAREN) level--;
    else if (level == 0) {
      int pri = get_priority(tokens[i].type);
      if (pri <= min_pri) {
        min_pri = pri;
        main_op = i;
      }
    }
  }
  return main_op;
}
static uint32_t eval(int p, int q, bool *success, Vtop* top) {
  //debug
  // printf("DEBUG: eval(%d, %d): ", p, q);
  //   for (int i = p; i <= q; i++) printf("%s ", tokens[i].str);
  //   printf("\n");

  if (p > q) {
    *success = false;
    return 0;
  }
  else if (p == q) {
    if (tokens[p].type == TK_NUM) {
      uint32_t val = 0;
      sscanf(tokens[p].str, "%u", &val);
      return val;
    }
    if (tokens[p].type == TK_HEX) {
      uint32_t val = 0;
      sscanf(tokens[p].str, "%x", &val);
      return val;
    }
    if (tokens[p].type == TK_REG) {
      return isa_reg_str2val(tokens[p].str, success, top);
    }
    *success = false;
    return 0;
  }
  else if (check_parentheses(p, q)) {
    return eval(p+1, q-1, success, top);
  }
  else {
    int op = find_main_operator(p, q);
    if (op < 0) {
      *success = false; return 0;
    }
    if (tokens[op].type == TK_DEREF) { //解引用
      uint32_t addr = eval(op+1, q, success, top);
      if (!(*success)) return 0;
      return vaddr_read(addr, 4);
    }
    uint32_t val1 = eval(p, op-1, success, top);
    uint32_t val2 = eval(op+1, q, success, top);
    if (!(*success)) return 0;
    switch (tokens[op].type) {
  case TK_PLUS:  
    *success = true; 
    return val1 + val2;
  case TK_MINUS: 
    *success = true; 
    return val1 - val2;
  case TK_MUL:   
    *success = true; 
    return val1 * val2;
  case TK_DIV:
    if (val2 == 0) {
      printf("除零错误！\n");
      *success = false; return 0;
    }
    *success = true; 
    return val1 / val2;
  case TK_EQ:  
    *success = true; 
    return val1 == val2;
  case TK_NEQ: 
    *success = true; 
    return val1 != val2;
  case TK_AND: 
    *success = true; 
    return val1 && val2;
  default:
    *success = false;
    printf("未知运算符\n");
    return 0;
}
  }
}

uint32_t expr_eval(const char *e, bool *success, Vtop* top) {
  // printf("DEBUG: expr_eval called, input = %s\n", e);
  init_regex();
  if (!make_token(e)) {
    *success = false;
    return 0;
  }
  return eval(0, nr_token - 1, success, top);
}