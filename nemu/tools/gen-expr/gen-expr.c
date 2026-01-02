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

// #include <stdint.h>
// #include <stdio.h>
// #include <stdlib.h>
// #include <time.h>
// #include <assert.h>
// #include <string.h>
// #include <limits.h>


// // this should be enough
// static char buf[65536] = {};
// static char code_buf[65536 + 128] = {}; // a little larger than `buf`
// static char *code_format =
// "#include <stdio.h>\n"
// "int main() { "
// "  unsigned result = %s; "
// "  printf(\"%%u\", result); "
// "  return 0; "
// "}";

// #define MAX_DEPTH 8
// #define MAX_LEN 65500 //留余量
// //随机生成0~n~1
// static uint32_t choose(uint32_t n) {
//   return rand() % n;
// }

// // 随机插空格
// static void maybe_insert_space() {
//   if (choose(5) == 0 && strlen(buf) + 1 < MAX_LEN) strcat(buf, " ");
// }

// // 控制生成的数字非0，避免除零情况
// static void gen_num() {
//   char num[16];
//   maybe_insert_space();
//   // 始终生成 1 ~ 999 的数字
//   sprintf(num, "%u", (rand() % 999) + 1);
//   if (strlen(buf) + strlen(num) + 1 < MAX_LEN)
//     strcat(buf, num);
//   maybe_insert_space();
// }

// static void gen_rand_op() {
//   const char ops[] = {'+', '-', '*', '/'};
//   maybe_insert_space();
//   int i = choose(4);
//   int len = strlen(buf);
//   // 避免溢出
//   if (len + 2 < MAX_LEN) {
//     buf[len] = ops[i];
//     buf[len + 1] = '\0';
//     maybe_insert_space();
//   }
// }



// // static void gen_rand_expr() {
// //   //buf[0] = '\0';
// //   switch (choose(3)) {
// //     case 0:
// //       gen_num();
// //       break;
// //     case 1:
// //       strcat(buf, "(");
// //       gen_rand_expr();
// //       strcat(buf, ")");
// //       break;
// //     default:
// //       gen_rand_expr();
// //       gen_rand_op();
// //       gen_rand_expr();
// //       break;
// //   }
// // }

// // int main(int argc, char *argv[]) {
// //   int seed = time(0);
// //   srand(seed);
// //   int loop = 1;
// //   if (argc > 1) {
// //     sscanf(argv[1], "%d", &loop);
// //   }
// //   int i;
// //   for (i = 0; i < loop; i ++) {
// //     buf[0] = '\0'; //每次循环内容重置
// //     gen_rand_expr();

// //     sprintf(code_buf, code_format, buf);

// //     FILE *fp = fopen("/tmp/.code.c", "w");
// //     assert(fp != NULL);
// //     fputs(code_buf, fp);
// //     fclose(fp);

// //     int ret = system("gcc /tmp/.code.c -o /tmp/.expr");
// //     if (ret != 0) continue;

// //     fp = popen("/tmp/.expr", "r");
// //     assert(fp != NULL);

// //     int result;
// //     ret = fscanf(fp, "%d", &result);
// //     pclose(fp);

// //     printf("%u %s\n", result, buf);
// //   }
// //   return 0;
// // }

// int cur_depth = 0;

// // 优化：分母递归时只生成数字，加速且防止分母为0
// static void gen_rand_expr(int as_denominator) {
//   if (cur_depth > MAX_DEPTH || strlen(buf) > MAX_LEN - 40) {
//     gen_num();
//     return;
//   }
//   cur_depth++;
//   int op_type = choose(6); // 让数字概率较低
//   if (as_denominator) op_type = 0;
//   switch (op_type) {
//     case 0: case 1:
//       gen_num();
//       break;
//     case 2:
//       if (strlen(buf) + 2 > MAX_LEN) { gen_num(); break; }
//       maybe_insert_space();
//       strcat(buf, "(");
//       gen_rand_expr(0);
//       strcat(buf, ")");
//       maybe_insert_space();
//       break;
//     default:
//       gen_rand_expr(0);
//       gen_rand_op();
//       if (buf[strlen(buf)-1] == '/')
//         gen_rand_expr(1); // 分母只生成数字
//       else
//         gen_rand_expr(0);
//       break;
//   }
//   cur_depth--;
// }

// int main(int argc, char *argv[]) {
//   int seed = time(0);
//   srand(seed);
//   int loop = 1;
//   if (argc > 1) sscanf(argv[1], "%d", &loop);
//   for (int i = 0; i < loop; i ++) {
//     buf[0] = '\0'; cur_depth = 0;
//     gen_rand_expr(0);
//     sprintf(code_buf, code_format, buf);

//     FILE *fp = fopen("/tmp/.code.c", "w"); assert(fp != NULL);
//     fputs(code_buf, fp); fclose(fp);

//     int ret = system("gcc /tmp/.code.c -o /tmp/.expr 2>/dev/null");
//     if (ret != 0) continue;
//     fp = popen("/tmp/.expr", "r");
//     if (!fp) continue;
//     int result;
//     ret = fscanf(fp, "%d", &result);
//     pclose(fp);
//     if (ret == 1 && result >= 0 && result <= INT_MAX) {
//       printf("%d %s\n", result, buf);
//     }
//   }
//   return 0;
// }

//左结合
// #include <stdio.h>
// #include <stdlib.h>
// #include <string.h>
// #include <time.h>
// #include <limits.h>
// #include <assert.h>

// // 支持超长表达式
// #define MAX_LEN 65536
// #define MAX_DEPTH 8

// // 用于生成表达式的临时字符串缓冲区
// static char buf[MAX_LEN];

// // 随机整数区间 [a, b]
// static int rand_in_range(int a, int b) {
//     return a + rand() % (b - a + 1);
// }

// // 在 buf 后追加内容
// static void put_str(const char *s) {
//     if (strlen(buf) + strlen(s) < MAX_LEN) strcat(buf, s);
// }

// // 末尾写一个运算符
// static void put_char(char c) {
//     char s[2] = {c, 0};
//     put_str(s);
// }

// // 生成随机数字（1~999，分母时保证非0）
// static void gen_num(int as_denominator) {
//     int minv = as_denominator ? 1 : 0;
//     int v = rand_in_range(minv, 999);
//     char tmp[16];
//     sprintf(tmp, "%d", v);
//     put_str(tmp);
// }

// // 递归生成表达式；参数 as_denominator 表示此表达式要作为分母（防止为0）
// static void gen_expr(int depth, int as_denominator) {
//     // 控制递归深度或生成叶子
//     if (depth > MAX_DEPTH || rand() % 4 == 0) {
//         gen_num(as_denominator);
//         return;
//     }
//     int r = rand() % 3;
//     if (r == 0) { // 括号表达式
//         put_char('(');
//         gen_expr(depth + 1, 0);
//         put_char(')');
//     } else { // 二元表达式
//         // 随机运算符
//         int op_type = rand() % 4;
//         char op = "+-*/"[op_type];

//         // 对于除法，右边一定不能为0
//         if (op == '/') {
//             // 左：任意表达式；右：分母
//             gen_expr(depth + 1, 0);
//             put_char(op);
//             gen_expr(depth + 1, 1);  // as_denominator=1:生成非0整数
//         } else {
//             // 普通二元表达式（主运算符在最外层）
//             gen_expr(depth + 1, 0);
//             put_char(op);
//             gen_expr(depth + 1, 0);
//         }
//     }
// }

// // 输出为 C 代码并计算其值
// int main(int argc, char *argv[]) {
//     int loop = 1;
//     if (argc > 1) loop = atoi(argv[1]);
//     srand(time(0));

//     static char code_buf[MAX_LEN + 128];
//     static const char *code_format =
//         "#include <stdio.h>\n"
//         "int main() { unsigned res = %s; printf(\"%%u\", res); return 0; }";
    
//     int out_cnt = 0;
//     while (out_cnt < loop) {
//         buf[0] = 0;
//         gen_expr(0, 0);

//         sprintf(code_buf, code_format, buf);

//         // 写入临时C文件
//         FILE *fp = fopen("/tmp/.code.c", "w");
//         assert(fp != NULL);
//         fputs(code_buf, fp);
//         fclose(fp);

//         // 编译并运行
//         int ret = system("gcc /tmp/.code.c -o /tmp/.expr 2>/dev/null");
//         if (ret != 0) continue;
//         fp = popen("/tmp/.expr", "r");
//         if (!fp) continue;

//         unsigned result;
//         ret = fscanf(fp, "%u", &result);
//         pclose(fp);

//         if (ret == 1 && result <= INT_MAX) {
//             printf("%u %s\n", result, buf);
//             out_cnt++;
//         }
//         // 否则丢弃重新生成
//     }
//     return 0;
// }

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>
#include <assert.h>
#include <stdint.h>
#include <limits.h>

// 缓冲区设定
#define MAX_LEN 65536
#define MAX_DEPTH 8

static char buf[MAX_LEN];          // input普通表达式
static char buf_unsigned[MAX_LEN]; // 每个数字都U，给C求值用

// 随机生成[0, n-1]
static uint32_t choose(uint32_t n) {
    return rand() % n;
}

//char *strcat(char *dest, const char *src)
//__restrict__ 指的是dest和src不会指向重叠的区域
// 随机插入空格
static void maybe_insert_space(char *b) {
    if (choose(5) == 0 && strlen(b) + 1 < MAX_LEN) strcat(b, " ");
}
// 同步插入两个缓冲区空格
static void maybe_insert_space2() {
    maybe_insert_space(buf);
    maybe_insert_space(buf_unsigned);
}

// 生成数字到两个buf
static void gen_num() {
    char num[32], numU[32];
    maybe_insert_space2();
    uint32_t val = (rand() % 999) + 1;
    sprintf(num, "%u", val);
    sprintf(numU, "%uU", val);
    if (strlen(buf) + strlen(num) + 1 < MAX_LEN &&
        strlen(buf_unsigned) + strlen(numU) + 1 < MAX_LEN) {
        strcat(buf, num);
        strcat(buf_unsigned, numU);
    }
    maybe_insert_space2();
}

// 操作符同步写到两个buf
static void gen_rand_op() {
    const char ops[] = {'+', '-', '*', '/'};
    maybe_insert_space2();
    int i = choose(4);
    int len = strlen(buf);
    int lenU = strlen(buf_unsigned);
    if (len + 2 < MAX_LEN && lenU + 2 < MAX_LEN) {
        buf[len] = ops[i];        buf[len + 1] = '\0';
        buf_unsigned[lenU] = ops[i]; buf_unsigned[lenU + 1] = '\0';
        maybe_insert_space2();
    }
}

// 递归生成表达式
static int cur_depth = 0;
static void gen_rand_expr(int as_denominator) {
    if (cur_depth > MAX_DEPTH || strlen(buf) > MAX_LEN - 40) {
        gen_num();
        return;
    }
    cur_depth++;
    int op_type = choose(6); // 让数字概率较高
    if (as_denominator) op_type = 0;

    switch (op_type) {
        case 0: case 1:
            gen_num();
            break;
        case 2:
            if (strlen(buf) + 2 > MAX_LEN) { gen_num(); break; }
            maybe_insert_space2();
            strcat(buf, "(");        strcat(buf_unsigned, "(");
            gen_rand_expr(0);
            strcat(buf, ")");        strcat(buf_unsigned, ")");
            maybe_insert_space2();
            break;
        default:
            gen_rand_expr(0);
            gen_rand_op();
            // 如果当前是除法, 分母必须直接是数字，保证不会表达式型分母算0
            if (buf[strlen(buf)-1] == '/' && buf_unsigned[strlen(buf_unsigned)-1] == '/')
                gen_num();
            else
                gen_rand_expr(0);
            break;
    }
    cur_depth--;
}


int main(int argc, char *argv[]) {
    int seed = time(0);     //随机种子
    srand(seed);
    int loop = 1;
    if (argc > 1) sscanf(argv[1], "%d", &loop);

    static char code_buf[MAX_LEN + 128];
    static const char *code_format =
        "#include <stdio.h>\n"
        "int main() { unsigned result = %s; printf(\"%%u\", result); return 0; }";

    int out_cnt = 0;
    while (out_cnt < loop) {
        buf[0] = '\0';
        buf_unsigned[0] = '\0';
        cur_depth = 0;
        gen_rand_expr(0);

        sprintf(code_buf, code_format, buf_unsigned);

        FILE *fp = fopen("/tmp/.code.c", "w"); assert(fp != NULL);
        fputs(code_buf, fp); fclose(fp);

        int ret = system("gcc /tmp/.code.c -o /tmp/.expr 2>/dev/null");
        if (ret != 0) continue;
        fp = popen("/tmp/.expr", "r");
        if (!fp) continue;
        unsigned result;
        ret = fscanf(fp, "%u", &result);
        pclose(fp);
        if (ret == 1) {
            printf("%u %s\n", result, buf); //写进input里的东西
            out_cnt++;
        }
    }
    return 0;
}


