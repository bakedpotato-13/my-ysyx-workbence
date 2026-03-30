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

#include "sdb.h"

#include <assert.h>
#include <string.h>
#define NR_WP 32

typedef struct watchpoint {
  int NO;              //监视点编号
  struct watchpoint *next;  //指向下一个链表节点

  char expr[256];  // Watchpoint expression
  word_t old_value;    // 这个表达式上一次的值

  /* TODO: Add more members if necessary */

} WP;

static WP wp_pool[NR_WP] = {};
static WP *head = NULL, *free_ = NULL;

//监视点池初始化串连成一个空闲WP链表
void init_wp_pool() {
  int i;
  for (i = 0; i < NR_WP; i ++) {
    wp_pool[i].NO = i;
    wp_pool[i].next = (i == NR_WP - 1 ? NULL : &wp_pool[i + 1]);
  }

  head = NULL;
  free_ = wp_pool;
}

/* TODO: Implement the functionality of watchpoint */

// 从free链取一个空闲WP，加入有效链表head
WP* new_wp() {
  if (free_ == NULL) {
    assert(0);  // 没空闲WP，直接报错退出
  }
  WP *wp = free_;
  free_ = free_->next;
  wp->next = head;
  head = wp;

  // 可初始化其它成员
  wp->expr[0] = '\0';
  wp->old_value = 0;

  return wp;
}

// 把WP移回free链表
void free_wp(WP *wp) {
  if (head == NULL || wp == NULL) {
    return;
  }
  // 从head(有效链)移除wp结点
  if (wp == head) {
    head = wp->next;
  }
  else {
    WP *prev = head;
    while (prev->next != NULL && prev->next != wp) {
      prev = prev->next;
    }
    if (prev->next == wp)
      prev->next = wp->next;
  }

  // 放回free链表头
  wp->next = free_;
  free_ = wp;
}

//根据表达式字符串设置监视点
WP* add_watchpoint(const char* expr_str) {
  WP *wp = new_wp();
  strncpy(wp->expr, expr_str, sizeof(wp->expr) - 1);
  wp->expr[sizeof(wp->expr) - 1] = '\0';
  bool success = true;
  wp->old_value = expr((char*)expr_str, &success);
  if (!success) {
    printf("表达式有误，无法设置监视点\n");
    free_wp(wp);
    return NULL;
  }
  printf("设置监视点 %d: %s (初值: %u)\n", wp->NO, wp->expr, wp->old_value);
  return wp;
}

//删除指定NO的监视点
bool delete_watchpoint(int NO) {
  WP *wp = head;
  while (wp != NULL) {
    if (wp->NO == NO) {
      free_wp(wp);
      printf("删除监视点 %d 成功\n", NO);
      return true;
    }
    wp = wp->next;
  }
  printf("未找到编号为 %d 的监视点\n", NO);
  return false;
}

// info w时调用，打印所有已用监视点信息
void list_watchpoints() {
  WP *wp = head;
  if (!wp) { printf("无监视点\n"); return; }
  printf("%-6s %-24s %-10s\n", "Num", "Expr", "Old Value");
  while (wp) {
    //printf("%-6d %-24s %-10u\n", wp->NO, wp->expr, wp->old_value);
    printf("%-6d %-24s 0x%08x\n", wp->NO, wp->expr, wp->old_value);
    wp = wp->next;
  }
}

// 每次指令后调用，检查所有wp，发生变化暂停NEMU
bool scan_watchpoint_change() {
  WP *wp = head;
  bool hit = false;
  while (wp) {
    bool success = true;
    word_t cur_value = expr(wp->expr, &success);
    if (success && cur_value != wp->old_value) {
      //printf("监视点 %d 触发: %s\n  old = %u\n  new = %u\n", wp->NO, wp->expr, wp->old_value, cur_value);
      printf("监视点 %d 触发: %s\n  old = 0x%08x\n  new = 0x%08x\n", wp->NO, wp->expr, wp->old_value, cur_value);
      wp->old_value = cur_value;
      hit = true;
      // 此处可多点并发触发，也可直接break;
    }
    wp = wp->next;
  }
  return hit;
}

// 其它可选辅助：枚举、查找等
WP* get_head() {
  return head;
}