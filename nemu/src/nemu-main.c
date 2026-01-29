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

#include <common.h>


//自己添加的头文件

#include <stdio.h>
#include <stdbool.h>
#include <stdint.h>
#include <string.h>
#include "./monitor/sdb/sdb.h"

void init_monitor(int, char *[]);
void am_init_monitor();
void engine_start();
int is_exit_status_bad();

//添加的表达式子求值的自动化测试

// static void batch_test_expr() {
//   FILE *fp = fopen("/home/miller/Desktop/ysyx-workbench/nemu/tools/gen-expr/input", "r");
//   if (!fp) {
//     printf("No input file, skip auto expr test.\n");
//     return;
//   }
//   char buf[65536];
  

//   // while (fgets(buf, sizeof(buf), fp)) {
//   //   unsigned std_ans;
//   //   char exp[65536];
//   //   if (sscanf(buf, "%u %[^\n]", &std_ans, exp) != 2) {
//   //     printf("Parse error: line %d: %s", line + 1, buf);
//   //     continue;
//   //   }

//   //   bool success = true;
//   //   word_t my_ans = expr(exp, &success);
//   //   if (!success) {
//   //     printf("Line %d: expr failed! exp=%s\n", line+1, exp);
//   //   } else {
//   //     printf("Line %d: expr OK! result=%u exp=%s\n", line+1, my_ans, exp);
//   //   }

//   //   line++;
//   // }
//   // fclose(fp);

//   // while (fgets(buf, sizeof(buf), fp)) {
//   //   unsigned std_ans;
//   //   char exp[65536];
//   //   if (sscanf(buf, "%u %[^\n]", &std_ans, exp) != 2) {
//   //     printf("Parse error: line %d: %s", line + 1, buf);
//   //     continue;
//   //   }
//   //   printf("Line %d: %u |%s|\n", line+1, std_ans, exp);
//   //   line++;
//   // }
//   // printf("expr=%p\n", expr);
//   // fclose(fp);

//   int line = 0, pass = 0;
//   while (fgets(buf, sizeof(buf), fp)) {
//     unsigned std_ans;
//     char exp[65536];
//     if (sscanf(buf, "%u %[^\n]", &std_ans, exp) != 2) continue;
//     bool success = true;
//     word_t my_ans = expr(exp, &success);
//     if (!success) {
//       printf("Line %d: expr failed! exp=%s\n", line+1, exp);
//     } else if (my_ans != std_ans) {
//       printf("Line %d: mismatch! std=%u mine=%u exp=%s\n", line+1, std_ans, my_ans, exp);
//     } else {
//       pass++;
//     }
//     line++;
//   }
//   // printf("[expr auto test] Pass %d / %d\n", pass, line);
//   printf("pass:%d all:%d\n", pass, line);
//   fclose(fp);
// }

int main(int argc, char *argv[]) {

  

  /* Initialize the monitor. */
#ifdef CONFIG_TARGET_AM
  am_init_monitor();
#else
  init_monitor(argc, argv);
#endif

  // batch_test_expr();
  /* Start engine. */
  engine_start();

  return is_exit_status_bad();
}
