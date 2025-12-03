#pragma once

#include "LogEnum.h"
#include "Debug.h"

// 前向声明
struct LogConfig;
typedef struct LogConfig LogConfig;

struct LogConfigData;
typedef struct LogConfigData LogConfigData;

struct LogConfigMethod;
typedef struct LogConfigMethod LogConfigMethod;

// 配置类
struct LogConfig {
    LogConfigData* data;
    LogConfigMethod* method;
};
// 方法表
struct LogConfigMethod {
    // 单例
    LogConfig* (*get_instance)(void);
    void (*destroy)(LogConfig* self);

    // Getter
    const char* (*get_format)(LogConfig* self);
    const char* (*get_file_path)(LogConfig* self);
    long long (*get_max_size)(LogConfig* self);
    LogType (*get_log_type)(LogConfig* self);
    LogLevel (*get_log_level)(LogConfig* self);
    int (*get_flush_interval_ms)(LogConfig* self);
    int (*get_flush_count_threshold)(LogConfig* self);

    // Setter（链式调用）
    LogConfig* (*set_format)(LogConfig* self, const char* format);
    LogConfig* (*set_file_path)(LogConfig* self, const char* file_path);
    LogConfig* (*set_max_size)(LogConfig* self, long long max_size);
    LogConfig* (*set_log_type)(LogConfig* self, LogType log_type);
    LogConfig* (*set_log_level)(LogConfig* self, LogLevel log_level);
    LogConfig* (*set_flush_interval_ms)(LogConfig* self, int interval);
    LogConfig* (*set_flush_count_threshold)(LogConfig* self, int threshold);
};

// 全局单例获取函数
LogConfig* LogConfig_get_instance(void);