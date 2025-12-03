#pragma once
#include "Debug.h"
#include <stddef.h>
#include "LogEnum.h"
#include "LogConfig.h"

typedef struct LogCache LogCache;
typedef struct LogCacheData LogCacheData;
typedef struct LogCacheMethod LogCacheMethod;

// LogCache 核心结构体
struct LogCache {
    LogCacheMethod* method;
    LogCacheData* data;
};

// 方法表（对外提供的接口）
struct LogCacheMethod {
    // 获取单例实例
    LogCache* (*get_instance)(void);
    // 销毁实例
    void (*destroy)(LogCache* self);
    // 添加日志到缓存
    void (*AddLog)(LogCache* self, LogLevel level, const char* message, const char* file, int line);
    // 手动刷新缓存到文件
    void (*Flush)(LogCache* self);
    // 启动消费者线程（异步刷新）
    void (*start_consumer)(LogCache* self);
    // 停止消费者线程
    void (*stop_consumer)(LogCache* self);
    // 获取当前文件编号（当天自增、跨天归零）
    size_t (*get_file_num)(LogCache* self);
    // 设置文件编号（仅用于特殊场景）
    void (*set_file_num)(LogCache* self, size_t num);
    // 获取缓存总容量
    size_t (*get_capacity)(LogCache* self);
    // 获取当前缓存日志条数
    size_t (*get_count)(LogCache* self);
    // 获取消费者线程运行状态
    int (*get_running)(LogCache* self);
    // 设置消费者线程运行状态
    void (*set_running)(LogCache* self, int running);
    // 获取关联的 LogConfig 配置
    LogConfig* (*get_config)(LogCache* self);
    // 设置关联的 LogConfig 配置
    void (*set_config)(LogCache* self, LogConfig* config);
};

// 全局单例获取函数
LogCache* LogCache_get_instance(void);