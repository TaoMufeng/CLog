#pragma once
#include <stdio.h>
#include <stdarg.h>

extern FILE* g_debug_fp;
extern int g_debug_enable;

void Debug_init(int enable, const char* path);
void Debug_destroy(void);

// 用真正的函数，而不是宏
void Debug_print(const char* fmt, ...);