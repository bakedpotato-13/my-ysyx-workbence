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
//表达式字符串 -> [正则分词] -> Token数组 -> [特殊符号处理] -> [递归分治求值] -> 结果
#include <isa.h>

#include <memory/vaddr.h> //解*所调用的头文件
/* We use the POSIX regex functions to process regular expressions.
 * Type 'man regex' for more information about POSIX regex functions.
 */
#include <regex.h>
/// @brie
enum {
  TK_NOTYPE = 256, TK_EQ,
  TK_NUM, //十进制整数
  TK_HEX, //十六进制整数
  TK_PLUS, //+
  TK_MINUS, //-
  TK_MUL, //*
  TK_DIV, // /
  TK_LPAREN, //(
  TK_RPAREN, //)
  TK_REG, // 支持寄存器
  TK_NEQ, // 不等于
  TK_AND, // 逻辑与
  TK_DEREF, // 解引用
  /* TODO: Add more token types */

};

static struct rule {
  const char *regex;
  int token_type;
} rules[] = {

  /* TODO: Add more rules.
   * Pay attention to the precedence level of different rules.
   */

  {" +", TK_NOTYPE},    // spaces
  {"\\+", TK_PLUS},         // plus 由于\在C里是转义字符，传给正则引擎的是\+,因为在正则表达式里这是特殊含义字符需要\+来匹配
  {"==", TK_EQ},        // equal
  {"!=", TK_NEQ},      // not equal
  {"&&", TK_AND},      // logical and
  {"-", TK_MINUS},
  {"\\*", TK_MUL},     // 星号，先按乘法，后续处理为DEREF 
  {"/", TK_DIV},
  {"\\(", TK_LPAREN},
  {"\\)", TK_RPAREN},
  {"0[xX][0-9a-fA-F]+", TK_HEX}, // hex
  {"[0-9]+", TK_NUM},
  {"\\$[a-zA-Z0-9]+", TK_REG}, // register
};

//#define NR_REGEX ARRLEN(rules)
#define NR_REGEX (sizeof(rules) / sizeof(rules[0]))

static regex_t re[NR_REGEX] = {};

/* Rules are used for many times.
 * Therefore we compile them only once before any usage.
 */
//正则编译 遍历所有规则，把它们的`regex`字符串编译成`regex_t`对象，存在`re[]`里。这步只需做一次。
void init_regex() {
  int i;
  char error_msg[128];
  int ret;

  for (i = 0; i < NR_REGEX; i ++) {
    ret = regcomp(&re[i], rules[i].regex, REG_EXTENDED); //编译我们的正则表达式
    if (ret != 0) {
      regerror(ret, &re[i], error_msg, 128);
      panic("regex compilation failed: %s\n%s", error_msg, rules[i].regex);
    }
  }
}

// typedef struct token {
//   int type;
//   char str[32];
// } Token;

// static Token tokens[32] __attribute__((used)) = {};
// static int nr_token __attribute__((used))  = 0;

typedef struct token {
  int type;
  char str[32];
} Token;

// 改成支持超长表达式（65536只是常用极限数，适合自动生成测试）
static Token tokens[65536] __attribute__((used)) = {};
static int nr_token __attribute__((used))  = 0;

static bool make_token(char *e) {
  int position = 0;
  int i;
  regmatch_t pmatch;

// typedef struct {
//   regoff_t rm_so; // 匹配子串在原字符串中的起始下标（Start Offset）
//   regoff_t rm_eo; // 匹配子串在原字符串中的结束下标（End Offset, 不包括这个位置）
// } regmatch_t;

  nr_token = 0; //已经识别的token数量

// int regexec(const regex_t *preg, const char *string,
//             size_t nmatch, regmatch_t pmatch[], int eflags);
// preg：指向编译好正则表达式（即 regcomp得到的 regex 结构体）的指针。
// string：要被匹配的目标字符串。
// nmatch：pmatch 的长度（要捕获多少分组）。
// pmatch：用于存储每一个捕获分组在 string 里的起止位置，是一个 regmatch_t 数组。
// eflags：额外选项（比如忽略大小写等，通常设为0）。

  while (e[position] != '\0') {
    /* Try all rules one by one. */
    for (i = 0; i < NR_REGEX; i ++) {
      if (regexec(&re[i], e + position, 1, &pmatch, 0) == 0 && pmatch.rm_so == 0) {
        char *substr_start = e + position; //这个是用于给后面的log显示蓝字的内容
        int substr_len = pmatch.rm_eo;

        Log("match rules[%d] = \"%s\" at position %d with len %d: %.*s",
            i, rules[i].regex, position, substr_len, substr_len, substr_start); //显示匹配信息的内容,就是那一堆蓝色的字

        if (nr_token >= sizeof(tokens)/sizeof(tokens[0])) {
          printf("token个数过多，超出最大容量，词法分析失败！\n");
          return false;
        }

        switch (rules[i].token_type) {
          case TK_NOTYPE: /* 不保存空格 */ break;
          case TK_NUM:
            tokens[nr_token].type = TK_NUM;
            int copylen = substr_len > 31 ? 31 : substr_len;
            strncpy(tokens[nr_token].str, e + position, copylen);
            tokens[nr_token].str[copylen] = '\0'; // 保证结尾有'\0'
            nr_token++;
            break;
          default:
            tokens[nr_token].type = rules[i].token_type;
            int sym_len = substr_len > 31 ? 31 : substr_len;
            strncpy(tokens[nr_token].str, e + position, sym_len); // 把符号本身也存下来
            tokens[nr_token].str[sym_len] = '\0';
            nr_token++;
        }

        position += substr_len;

        /* TODO: Now a new token is recognized with rules[i]. Add codes
         * to record the token in the array `tokens'. For certain types
         * of tokens, some extra actions should be performed.
         */

        

        break;
      }
    }

    if (i == NR_REGEX) {
      printf("no match at position %d\n%s\n%*.s^\n", position, e, position, "");
      return false;
    }
  }

  return true;
}

static bool check_parentheses(int p, int q) {
  if (tokens[p].type != TK_LPAREN || tokens[q].type != TK_RPAREN) return false;
  int level = 0;
  for (int i = p; i <= q; ++i) {
    if (tokens[i].type == TK_LPAREN) level++;
    else if (tokens[i].type == TK_RPAREN) level--;
    if (level == 0 && i < q) return false; // 提前闭合说明外层不是包裹
  }
  return level == 0;
}

static int get_priority(int type) {
  // 越小优先级越低
  switch(type) {
    case TK_AND:   return 1;
    case TK_EQ: case TK_NEQ: return 2;
    case TK_PLUS: case TK_MINUS: return 3;
    case TK_MUL: case TK_DIV: return 4;
    case TK_DEREF: return 5;
    default: return 10;
  }
}

// 找主运算符（同层最低优先级的最右边符号）
static int find_main_operator(int p, int q) {
  int min_pri = 100, main_op = -1, level = 0;
  for (int i = p; i <= q; ++i) {
    if (tokens[i].type == TK_LPAREN) level++;
    else if (tokens[i].type == TK_RPAREN) level--;
    else if (level == 0) {
      int pri = get_priority(tokens[i].type);
      // 取优先级<=min且最右一个
      if (pri <= min_pri) {
        min_pri = pri;
        main_op = i;
      }
    }
  }
  return main_op;
}

// static int find_main_operator(int p, int q) {
//   int min_pri = 10, main_op = -1;
//   int level = 0;
//   for (int i = p; i <= q; ++i) {
//     if (tokens[i].type == TK_LPAREN) level++;
//     else if (tokens[i].type == TK_RPAREN) level--;
//     else if (level == 0) {
//       int pri = -1;
//       if (tokens[i].type == TK_PLUS || tokens[i].type == TK_MINUS) pri = 1;
//       else if (tokens[i].type == TK_MUL || tokens[i].type == TK_DIV) pri = 2;
//       if (pri != -1 && pri <= min_pri) {
//         min_pri = pri;
//         main_op = i;
//       }
//     }
//   }
//   return main_op;
// }


// static word_t eval(int p, int q, bool *success) {
//   if (p > q) {
//     *success = false;
//     return 0;
//   }
//   else if (p == q) {
//     // 单一token，必须是数字
//     if (tokens[p].type != TK_NUM) {
//       *success = false;
//       return 0;
//     }
//     word_t val = 0;
//     sscanf(tokens[p].str, "%u", &val); // 支持无符号整数
//     return val;
//   }
//   else if (check_parentheses(p, q)) {
//     return eval(p+1, q-1, success);
//   }
//   else {
//     int op = find_main_operator(p, q);
//     if (op == -1) { // 没有主运算符，非法表达式
//       *success = false;
//       return 0;
//     }
//     word_t val1 = eval(p, op-1, success);
//     word_t val2 = eval(op+1, q, success);

//     // 如果下层递归已经失败，这里直接返回
//     if (!(*success)) return 0;

//     switch (tokens[op].type) {
//       case TK_PLUS:  return (word_t)(val1 + val2);
//       case TK_MINUS: return (word_t)(val1 - val2);
//       case TK_MUL:   return (word_t)(val1 * val2);
//       case TK_DIV:
//         if (val2 == 0) {
//           printf("除零错误！\n");
//           *success = false;
//           return 0;
//         }
//         return (word_t)(val1 / val2);
//       default:
//         *success = false;
//         printf("未知运算符\n");
//         return 0;
//     }
//   }
// }

static word_t eval(int p, int q, bool *success) {
  if (p > q) {
    *success = false;
    return 0;
  }
  else if (p == q) {   // 处理单个token的情况
    if (tokens[p].type == TK_NUM) {
      word_t val = 0;
      sscanf(tokens[p].str, "%u", &val);
      return val;
    }
    if (tokens[p].type == TK_HEX) {
      word_t val = 0;
      sscanf(tokens[p].str, "%x", &val);
      return val;
    }
    if (tokens[p].type == TK_REG) {
      word_t regval = isa_reg_str2val(tokens[p].str, success);
      if (!(*success)) printf("寄存器读取失败: %s\n", tokens[p].str);
      return regval;
    }
    *success = false;
    return 0;
  }
  else if (check_parentheses(p, q)) {
    return eval(p+1, q-1, success); //处理整个区间被一对括号包住的情况
  }
  else {
    int op = find_main_operator(p, q); //找到本级优先级最低的主运算符
    if (op < 0) {
      *success = false;
      return 0;
    }
    if (tokens[op].type == TK_DEREF) {
      word_t addr = eval(op+1, q, success);
      if (!(*success)) return 0;
      // 从内存读取4字节
      return vaddr_read(addr, 4);
    }
    word_t val1 = eval(p, op-1, success);
    word_t val2 = eval(op+1, q, success);
    if (!(*success)) return 0;
    switch (tokens[op].type) {
      case TK_PLUS:  return val1 + val2;
      case TK_MINUS: return val1 - val2;
      case TK_MUL:   return val1 * val2;
      case TK_DIV:
        if (val2 == 0) {
          printf("除零错误！\n");
          *success = false; return 0;
        }
        return val1 / val2;
      case TK_EQ:  return val1 == val2;
      case TK_NEQ: return val1 != val2;
      case TK_AND: return val1 && val2;
      default:
        *success = false;
        printf("未知运算符\n");
        return 0;
    }
  }
}

word_t expr(char *e, bool *success) {
  if (!make_token(e)) {
    *success = false;
    return 0;
  }
  // 处理DEREF
  for (int i = 0; i < nr_token; i++) {
    if (tokens[i].type == TK_MUL &&
        (i == 0 ||
         tokens[i-1].type == TK_PLUS ||
         tokens[i-1].type == TK_MINUS ||
         tokens[i-1].type == TK_MUL ||
         tokens[i-1].type == TK_DIV ||
         tokens[i-1].type == TK_LPAREN ||
         tokens[i-1].type == TK_EQ ||
         tokens[i-1].type == TK_NEQ ||
         tokens[i-1].type == TK_AND)) {
      tokens[i].type = TK_DEREF;
    }
  }
  return eval(0, nr_token - 1, success);
}

// word_t expr(char *e, bool *success) {
//   if (!make_token(e)) {
//     *success = false;
//     return 0;
//   }

//   return eval(0, nr_token - 1, success);
//   // for (int i = 0; i < nr_token; ++i) {
//   //   printf("token[%d]: type=%d, str=\"%s\"\n", i, tokens[i].type, tokens[i].str);
//   // }
//   // *success = true; // 只要能分词就返回成功

//   return 0;
// }


