#ifndef __ITRACE_H__
#define __ITRACE_H__
#include <stdint.h>

// 先初始化（一般只需调用一次）
void itrace_init(const char* log_path); // 加一个参数指定输出日志路径

void itrace_record(uint32_t pc, uint32_t inst);
void itrace_output(void); // 输出并关闭日志文件

#endif