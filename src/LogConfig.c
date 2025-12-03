#include "../include/Debug.h"
#include "../include/LogConfig.h"
#include <stdio.h>
#include "../include/LogEnum.h"
#include <stdlib.h>
#include <string.h>

// 静态单例
static LogConfig* s_instance = NULL;

// 数据结构
struct LogConfigData {
    char* format;
    char* file_path;
    long long max_size;
    LogType log_type;
    LogLevel log_level;

    // 新增字段
    int flush_interval_ms;
    int flush_count_threshold;
};

// 前向声明
static LogConfig* LogConfig_get_instance_impl(void);
static void LogConfig_destroy_impl(LogConfig* self);

static const char* LogConfig_get_format(LogConfig* self);
static const char* LogConfig_get_file_path(LogConfig* self);
static long long LogConfig_get_max_size(LogConfig* self);
static LogType LogConfig_get_log_type(LogConfig* self);
static LogLevel LogConfig_get_log_level(LogConfig* self);
static int LogConfig_get_flush_interval_ms(LogConfig* self);
static int LogConfig_get_flush_count_threshold(LogConfig* self);

static LogConfig* LogConfig_set_format(LogConfig* self, const char* format);
static LogConfig* LogConfig_set_file_path(LogConfig* self, const char* file_path);
static LogConfig* LogConfig_set_max_size(LogConfig* self, long long max_size);
static LogConfig* LogConfig_set_log_type(LogConfig* self, LogType log_type);
static LogConfig* LogConfig_set_log_level(LogConfig* self, LogLevel log_level);
static LogConfig* LogConfig_set_flush_interval_ms(LogConfig* self, int interval);
static LogConfig* LogConfig_set_flush_count_threshold(LogConfig* self, int threshold);

// 方法表
static LogConfigMethod s_methods = {
    .get_instance = LogConfig_get_instance_impl,
    .destroy = LogConfig_destroy_impl,

    .get_format = LogConfig_get_format,
    .get_file_path = LogConfig_get_file_path,
    .get_max_size = LogConfig_get_max_size,
    .get_log_type = LogConfig_get_log_type,
    .get_log_level = LogConfig_get_log_level,
    .get_flush_interval_ms = LogConfig_get_flush_interval_ms,
    .get_flush_count_threshold = LogConfig_get_flush_count_threshold,

    .set_format = LogConfig_set_format,
    .set_file_path = LogConfig_set_file_path,
    .set_max_size = LogConfig_set_max_size,
    .set_log_type = LogConfig_set_log_type,
    .set_log_level = LogConfig_set_log_level,
    .set_flush_interval_ms = LogConfig_set_flush_interval_ms,
    .set_flush_count_threshold = LogConfig_set_flush_count_threshold
};

// 创建实例
static LogConfig* LogConfigCreate(void) {
    Debug_print("[LogConfig] Creating instance\n");
    LogConfig* self = (LogConfig*)malloc(sizeof(LogConfig));
    if (self == NULL) {
        Debug_print("[LogConfig] Failed to allocate memory for LogConfig\n");
        return NULL;
    }

    self->data = (LogConfigData*)malloc(sizeof(LogConfigData));
    if (self->data == NULL) {
        Debug_print("[LogConfig] Failed to allocate memory for LogConfigData\n");
        free(self);
        return NULL;
    }

    self->method = &s_methods;

    // 默认值初始化
    self->data->format = strdup("%time [%level] %message (%file:%line)");
    Debug_print("[LogConfig] Default format set to: %s\n", self->data->format);

    self->data->file_path = strdup("app.log");
    Debug_print("[LogConfig] Default file path set to: %s\n", self->data->file_path);

    self->data->max_size = 1024 * 1024 * 10; // 10MB
    Debug_print("[LogConfig] Default max size set to: %lld bytes\n", self->data->max_size);

    self->data->log_type = File;
    Debug_print("[LogConfig] Default log type set to: %s\n", LogTypeToString(self->data->log_type));

    self->data->log_level = Debug; // 补充默认日志级别
    Debug_print("[LogConfig] Default log level set to: %s\n", LogLevelToString(self->data->log_level));

    // 新增配置的默认值
    self->data->flush_interval_ms = 30000;   // 30秒
    Debug_print("[LogConfig] Default flush interval set to: %d ms\n", self->data->flush_interval_ms);

    self->data->flush_count_threshold = 10;  // 10条
    Debug_print("[LogConfig] Default flush count threshold set to: %d\n", self->data->flush_count_threshold);

    Debug_print("[LogConfig] Instance created\n");
    return self;
}

// 单例获取
static LogConfig* LogConfig_get_instance_impl(void) {
    Debug_print("[LogConfig] Getting instance\n");
    if (s_instance == NULL) {
        Debug_print("[LogConfig] Instance not found, creating new\n");
        s_instance = LogConfigCreate();
    } else {
        Debug_print("[LogConfig] Instance already exists\n");
    }
    return s_instance;
}

// 销毁
static void LogConfig_destroy_impl(LogConfig* self) {
    if (self == NULL) {
        Debug_print("[LogConfig] Destroy called with NULL instance\n");
        return;
    }

    Debug_print("[LogConfig] Destroying instance\n");
    if (self->data->format) {
        Debug_print("[LogConfig] Freeing format: %s\n", self->data->format);
        free(self->data->format);
    }
    if (self->data->file_path) {
        Debug_print("[LogConfig] Freeing file path: %s\n", self->data->file_path);
        free(self->data->file_path);
    }
    free(self->data);
    Debug_print("[LogConfig] Freed LogConfigData\n");
    free(self);
    Debug_print("[LogConfig] Freed LogConfig instance\n");

    if (s_instance == self) {
        s_instance = NULL;
        Debug_print("[LogConfig] Singleton cleared\n");
    }
}

// Getter
static const char* LogConfig_get_format(LogConfig* self) {
    if (!self || !self->data) {
        Debug_print("[LogConfig] get_format: Invalid instance\n");
        return NULL;
    }
    Debug_print("[LogConfig] get_format: %s\n", self->data->format);
    return self->data->format;
}

static const char* LogConfig_get_file_path(LogConfig* self) {
    if (!self || !self->data) {
        Debug_print("[LogConfig] get_file_path: Invalid instance\n");
        return NULL;
    }
    Debug_print("[LogConfig] get_file_path: %s\n", self->data->file_path);
    return self->data->file_path;
}

static long long LogConfig_get_max_size(LogConfig* self) {
    if (!self || !self->data) {
        Debug_print("[LogConfig] get_max_size: Invalid instance\n");
        return 0;
    }
    Debug_print("[LogConfig] get_max_size: %lld\n", self->data->max_size);
    return self->data->max_size;
}

static LogType LogConfig_get_log_type(LogConfig* self) {
    if (!self || !self->data) {
        Debug_print("[LogConfig] get_log_type: Invalid instance\n");
        return Console; // 默认返回Console
    }
    Debug_print("[LogConfig] get_log_type: %s\n", LogTypeToString(self->data->log_type));
    return self->data->log_type;
}

static LogLevel LogConfig_get_log_level(LogConfig* self) {
    if (!self || !self->data) {
        Debug_print("[LogConfig] get_log_level: Invalid instance\n");
        return Debug; // 默认返回Debug
    }
    Debug_print("[LogConfig] get_log_level: %s\n", LogLevelToString(self->data->log_level));
    return self->data->log_level;
}

static int LogConfig_get_flush_interval_ms(LogConfig* self) {
    if (!self || !self->data) {
        Debug_print("[LogConfig] get_flush_interval_ms: Invalid instance\n");
        return 0;
    }
    Debug_print("[LogConfig] get_flush_interval_ms: %d\n", self->data->flush_interval_ms);
    return self->data->flush_interval_ms;
}

static int LogConfig_get_flush_count_threshold(LogConfig* self) {
    if (!self || !self->data) {
        Debug_print("[LogConfig] get_flush_count_threshold: Invalid instance\n");
        return 0;
    }
    Debug_print("[LogConfig] get_flush_count_threshold: %d\n", self->data->flush_count_threshold);
    return self->data->flush_count_threshold;
}

// Setter（链式调用）
static LogConfig* LogConfig_set_format(LogConfig* self, const char* format) {
    if (!self || !self->data) {
        Debug_print("[LogConfig] set_format: Invalid instance\n");
        return self;
    }
    if (!format) {
        Debug_print("[LogConfig] set_format: NULL format provided\n");
        return self;
    }
    Debug_print("[LogConfig] set_format: Old=%s, New=%s\n", self->data->format, format);
    free(self->data->format);
    self->data->format = strdup(format);
    return self;
}

static LogConfig* LogConfig_set_file_path(LogConfig* self, const char* file_path) {
    if (!self || !self->data) {
        Debug_print("[LogConfig] set_file_path: Invalid instance\n");
        return self;
    }
    if (!file_path) {
        Debug_print("[LogConfig] set_file_path: NULL path provided\n");
        return self;
    }
    Debug_print("[LogConfig] set_file_path: Old=%s, New=%s\n", self->data->file_path, file_path);
    free(self->data->file_path);
    self->data->file_path = strdup(file_path);
    return self;
}

static LogConfig* LogConfig_set_max_size(LogConfig* self, long long max_size) {
    if (!self || !self->data) {
        Debug_print("[LogConfig] set_max_size: Invalid instance\n");
        return self;
    }
    Debug_print("[LogConfig] set_max_size: Old=%lld, New=%lld\n", self->data->max_size, max_size);
    self->data->max_size = max_size;
    return self;
}

static LogConfig* LogConfig_set_log_type(LogConfig* self, LogType log_type) {
    if (!self || !self->data) {
        Debug_print("[LogConfig] set_log_type: Invalid instance\n");
        return self;
    }
    Debug_print("[LogConfig] set_log_type: Old=%s, New=%s\n",
           LogTypeToString(self->data->log_type),
           LogTypeToString(log_type));
    self->data->log_type = log_type;
    return self;
}

static LogConfig* LogConfig_set_log_level(LogConfig* self, LogLevel log_level) {
    if (!self || !self->data) {
        Debug_print("[LogConfig] set_log_level: Invalid instance\n");
        return self;
    }
    Debug_print("[LogConfig] set_log_level: Old=%s, New=%s\n",
           LogLevelToString(self->data->log_level),
           LogLevelToString(log_level));
    self->data->log_level = log_level;
    return self;
}

static LogConfig* LogConfig_set_flush_interval_ms(LogConfig* self, int interval) {
    if (!self || !self->data) {
        Debug_print("[LogConfig] set_flush_interval_ms: Invalid instance\n");
        return self;
    }
    Debug_print("[LogConfig] set_flush_interval_ms: Old=%d, New=%d\n",
           self->data->flush_interval_ms, interval);
    self->data->flush_interval_ms = interval;
    return self;
}

static LogConfig* LogConfig_set_flush_count_threshold(LogConfig* self, int threshold) {
    if (!self || !self->data) {
        Debug_print("[LogConfig] set_flush_count_threshold: Invalid instance\n");
        return self;
    }
    Debug_print("[LogConfig] set_flush_count_threshold: Old=%d, New=%d\n",
           self->data->flush_count_threshold, threshold);
    self->data->flush_count_threshold = threshold;
    return self;
}

// 全局单例函数
LogConfig* LogConfig_get_instance(void) {
    Debug_print("[LogConfig] Global get_instance called\n");
    return LogConfig_get_instance_impl();
}