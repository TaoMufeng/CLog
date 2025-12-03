#include "../include/Debug.h"
#include <stdlib.h>
#include <string.h>

FILE* g_debug_fp = NULL;
int g_debug_enable = 0;

void Debug_init(int enable, const char* path) {
    g_debug_enable = enable;
    g_debug_fp = NULL;

    if (enable) {
        if (path && strlen(path) > 0) {
            g_debug_fp = fopen(path, "a");
            if (!g_debug_fp) g_debug_fp = stdout;
        } else {
            g_debug_fp = stdout;
        }
    }
}

void Debug_destroy(void) {
    if (g_debug_fp && g_debug_fp != stdout && g_debug_fp != stderr) {
        fclose(g_debug_fp);
    }
    g_debug_fp = NULL;
    g_debug_enable = 0;
}

// 真正的函数实现，不会有宏语法问题
void Debug_print(const char* fmt, ...) {
    if (!g_debug_enable || !g_debug_fp) return;

    va_list args;
    va_start(args, fmt);
    vfprintf(g_debug_fp, fmt, args);
    va_end(args);
    fflush(g_debug_fp);
}