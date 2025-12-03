#pragma once
#include "LogEnum.h"
#include <stdarg.h>
#include <stdio.h>
#include <stdlib.h>
#include "Debug.h"

struct Logger;
typedef struct Logger Logger;

struct LoggerMethod;
typedef struct LoggerMethod LoggerMethod;

struct Logger {
    LoggerMethod* method;
};

struct LoggerMethod {
    Logger* (*get_instance)(void);
    void (*destroy)(Logger* self);
    void (*Log)(Logger* self, LogLevel level, const char* message, const char* file, int line);
};

Logger* Logger_get_instance(void);

// 核心修复：用 ##__VA_ARGS__ 消除多余逗号，调整参数顺序
#define LOG(level, format, ...) Logger_LogV(level, __FILE__, __LINE__, format, ##__VA_ARGS__)
#define LOG_DEBUG(format, ...) LOG(Debug, format, ##__VA_ARGS__)
#define LOG_INFO(format, ...)  LOG(Info,  format, ##__VA_ARGS__)
#define LOG_WARN(format, ...)  LOG(Warn,  format, ##__VA_ARGS__)
#define LOG_ERROR(format, ...) LOG(Error, format, ##__VA_ARGS__)
#define LOG_FATAL(format, ...) \
do { \
Logger_LogV(Fatal, __FILE__, __LINE__, format, ##__VA_ARGS__); \
LogCache_get_instance()->method->Flush(LogCache_get_instance()); \
} while (0)

// 辅助函数声明（参数顺序：level → file → line → format → 可变参数）
void Logger_LogV(LogLevel level, const char* file, int line, const char* format, ...);