#pragma once
#include <stdbool.h>
#include "Debug.h"
// 字符串替换
char* util_replace(const char* str, const char* old_sub, const char* new_sub);

// 判断文件是否存在
bool util_file_exists(const char* path);

// 获取文件大小
long long util_get_file_size(const char* path);