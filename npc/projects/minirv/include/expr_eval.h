// expr_eval.h
#ifndef __EXPR_EVAL_H__
#define __EXPR_EVAL_H__
#include <stdint.h>
#include <stdbool.h>
struct Vtop;
#ifdef __cplusplus
extern "C" {
#endif

// 传入字符串expr/top实例，ok为输出是否成功，返回解析的数值
uint32_t expr_eval(const char* expr, bool* ok, Vtop* top);

#ifdef __cplusplus
}
#endif
#endif