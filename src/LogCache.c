#include "../include/Debug.h"
#include "../include/LogCache.h"
#include "../include/LogConfig.h"
#include "../include/LogFactory.h"
#include "../include/LogWriter.h"
#include "../include/LogEnum.h"
#include "../include/LogUtil.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <windows.h>
#include <time.h>

static LogCache* s_instance = NULL;

struct LogCacheData {
    char** buffer;         // 日志缓存数组（环形队列）
    size_t capacity;       // 缓存总容量（默认1024条）
    size_t head;           // 队头索引（取出方向）
    size_t tail;           // 队尾索引（插入方向）
    size_t count;          // 当前缓存中日志条数
    HANDLE mutex;          // 互斥锁（保护缓存操作线程安全）
    HANDLE cond;           // 条件变量（通知消费者线程刷新）
    HANDLE thread;         // 消费者线程句柄
    int running;           // 线程运行标志（1=运行，0=停止）
    LogConfig* config;     // 关联的日志配置（获取format、max_size等参数）
    size_t file_num;        // 当天日志文件编号（跨天归零，自增）
    char current_date[20]; // 当前日期（格式：YYYYMMDD，用于跨天判断）
    char current_file_path[256]; // 当前日志文件完整路径（缓存，避免重复拼接）
};

// 私有辅助函数声明
static LogCache* LogCache_Create(void);
static void LogCache_roll_file(LogCache* self);
static void LogCache_update_current_date(LogCache* self);
static bool LogCache_is_date_changed(LogCache* self);
static long long LogCache_get_current_file_size(LogCache* self);
static void LogCache_gen_current_file_path(LogCache* self);
static char* LogCache_get_current_time(void); // 获取当前时间字符串（%time替换值）
static char* LogCache_format_log(LogCache* self, LogLevel level, const char* message, const char* file, int line); // 格式化日志

// 方法实现声明
static void LogCache_destroy(LogCache* self);
static void LogCache_AddLog(LogCache* self, LogLevel level, const char* message, const char* file, int line);
static void LogCache_Flush(LogCache* self);
static DWORD WINAPI consumer_thread(void* arg);
static void LogCache_start_consumer(LogCache* self);
static void LogCache_stop_consumer(LogCache* self);
static size_t LogCache_get_file_num(LogCache* self);
static void LogCache_set_file_num(LogCache* self, size_t num);
static size_t LogCache_get_capacity(LogCache* self);
static size_t LogCache_get_count(LogCache* self);
static int LogCache_get_running(LogCache* self);
static void LogCache_set_running(LogCache* self, int running);
static LogConfig* LogCache_get_config(LogCache* self);
static void LogCache_set_config(LogCache* self, LogConfig* config);

// 方法表初始化
static LogCacheMethod s_methods = {
    .get_instance = LogCache_get_instance,
    .destroy = LogCache_destroy,
    .AddLog = LogCache_AddLog,
    .Flush = LogCache_Flush,
    .start_consumer = LogCache_start_consumer,
    .stop_consumer = LogCache_stop_consumer,
    .get_file_num = LogCache_get_file_num,
    .set_file_num = LogCache_set_file_num,
    .get_capacity = LogCache_get_capacity,
    .get_count = LogCache_get_count,
    .get_running = LogCache_get_running,
    .set_running = LogCache_set_running,
    .get_config = LogCache_get_config,
    .set_config = LogCache_set_config
};

/**
 * 私有辅助函数：获取当前时间字符串（格式：YYYY-MM-DD HH:MM:SS，适配%time）
 */
static char* LogCache_get_current_time(void) {
    static char time_str[30];
    time_t now = time(NULL);
    struct tm local_time;
    localtime_s(&local_time, &now);
    strftime(time_str, sizeof(time_str), "%Y-%m-%d %H:%M:%S", &local_time);
    return time_str;
}

/**
 * 核心辅助函数：根据config->format格式化日志，替换所有占位符
 */
static char* LogCache_format_log(LogCache* self, LogLevel level, const char* message, const char* file, int line) {
    LogConfig* config = self->method->get_config(self);
    const char* format = config->method->get_format(config); // 获取配置中的格式串
    if (!format) format = "%time [%level] %message (%file:%line)"; // 默认格式（防止为空）

    // 步骤1：替换%time
    char* log_temp1 = util_replace(format, "%time", LogCache_get_current_time());
    if (!log_temp1) return _strdup(message); // 替换失败则返回原消息

    // 步骤2：替换%level
    char* log_temp2 = util_replace(log_temp1, "%level", LogLevelToString(level));
    free(log_temp1); // 释放上一步临时字符串
    if (!log_temp2) return _strdup(message);

    // 步骤3：替换%message
    char* log_temp3 = util_replace(log_temp2, "%message", message);
    free(log_temp2);
    if (!log_temp3) return _strdup(message);

    // 步骤4：替换%file
    char* log_temp4 = util_replace(log_temp3, "%file", file ? file : "Unknown");
    free(log_temp3);
    if (!log_temp4) return _strdup(message);

    // 步骤5：替换%line（先将int转为字符串）
    char line_str[20];
    sprintf(line_str, "%d", line);
    char* full_log = util_replace(log_temp4, "%line", line_str);
    free(log_temp4);
    if (!full_log) return _strdup(message);

    return full_log;
}

/**
 * 私有辅助函数：更新当前日期（格式YYYYMMDD）
 */
static void LogCache_update_current_date(LogCache* self) {
    time_t now = time(NULL);
    struct tm local_time;
    localtime_s(&local_time, &now);
    strftime(self->data->current_date, sizeof(self->data->current_date), "%Y%m%d", &local_time);
}

/**
 * 私有辅助函数：判断是否跨天
 */
static bool LogCache_is_date_changed(LogCache* self) {
    char now_date[20];
    time_t now = time(NULL);
    struct tm local_time;
    localtime_s(&local_time, &now);
    strftime(now_date, sizeof(now_date), "%Y%m%d", &local_time);
    return strcmp(now_date, self->data->current_date) != 0;
}

/**
 * 私有辅助函数：获取当前日志文件大小（字节）
 */
static long long LogCache_get_current_file_size(LogCache* self) {
    if (self->data->current_file_path[0] == '\0') {
        return 0; // 路径为空，文件未创建
    }
    return util_get_file_size(self->data->current_file_path);
}

/**
 * 私有辅助函数：生成当前日志文件完整路径（basePath_YYYYMMDD_FileNum.log）
 */
static void LogCache_gen_current_file_path(LogCache* self) {
    LogConfig* cfg = self->method->get_config(self);
    const char* base_path = cfg->method->get_file_path(cfg);
    sprintf(self->data->current_file_path, "%s_%s_%zu.log",
            base_path ? base_path : "app",
            self->data->current_date,
            self->method->get_file_num(self));
}

/**
 * 私有辅助函数：触发文件滚动
 */
static void LogCache_roll_file(LogCache* self) {
    Debug_print("[LogCache] Trigger file roll\n");
    WaitForSingleObject(self->data->mutex, INFINITE);

    if (LogCache_is_date_changed(self)) {
        Debug_print("[LogCache] Date changed, reset file_num to 1\n");
        self->method->set_file_num(self, 1);
        LogCache_update_current_date(self);
    } else {
        size_t new_num = self->method->get_file_num(self) + 1;
        self->method->set_file_num(self, new_num);
        Debug_print("[LogCache] FileNum increment to %zu\n", new_num);
    }

    LogCache_gen_current_file_path(self);
    Debug_print("[LogCache] New log file path: %s\n", self->data->current_file_path);

    ReleaseMutex(self->data->mutex);
    LogCache_Flush(self);
}

/**
 * 私有构造函数：创建LogCache实例并初始化
 */
static LogCache* LogCache_Create(void) {
    Debug_print("[LogCache] Creating instance\n");
    LogCache* self = (LogCache*)calloc(1, sizeof(LogCache));
    if (!self) {
        Debug_print("[LogCache] Failed to allocate memory for LogCache\n");
        return NULL;
    }

    self->data = (LogCacheData*)calloc(1, sizeof(LogCacheData));
    if (!self->data) {
        Debug_print("[LogCache] Failed to allocate memory for LogCacheData\n");
        free(self);
        return NULL;
    }

    self->method = &s_methods;

    // 初始化缓存参数
    self->data->capacity = 1024;
    self->data->buffer = (char**)malloc(sizeof(char*) * self->data->capacity);
    if (!self->data->buffer) {
        Debug_print("[LogCache] Failed to allocate memory for buffer\n");
        free(self->data);
        free(self);
        return NULL;
    }
    for (size_t i = 0; i < self->data->capacity; i++) {
        self->data->buffer[i] = NULL;
    }

    // 初始化线程同步对象
    self->data->mutex = CreateMutex(NULL, FALSE, NULL);
    self->data->cond = CreateEvent(NULL, FALSE, FALSE, NULL);
    if (!self->data->mutex || !self->data->cond) {
        Debug_print("[LogCache] Failed to create mutex or event\n");
        CloseHandle(self->data->mutex);
        CloseHandle(self->data->cond);
        free(self->data->buffer);
        free(self->data);
        free(self);
        return NULL;
    }

    // 初始化状态变量
    self->data->head = 0;
    self->data->tail = 0;
    self->data->count = 0;
    self->data->running = 0;
    self->data->thread = NULL;
    self->data->file_num = 1;

    // 关联日志配置
    self->method->set_config(self, LogConfig_get_instance());

    // 初始化日期和文件路径
    LogCache_update_current_date(self);
    LogCache_gen_current_file_path(self);

    // 打印初始化参数（含格式串）
    LogConfig* cfg = self->method->get_config(self);
    long long max_file_size = cfg->method->get_max_size(cfg);
    const char* format = cfg->method->get_format(cfg);
    Debug_print("[LogCache] Instance created successfully. Init params: format='%s', max_file_size=%lld Byte, file_num=%zu, current_file_path=%s\n",
           format ? format : "%time [%level] %message (%file:%line)", max_file_size, self->data->file_num, self->data->current_file_path);

    return self;
}

/**
 * 全局接口：获取单例实例
 */
LogCache* LogCache_get_instance(void) {
    Debug_print("[LogCache] Getting instance\n");
    if (!s_instance) {
        Debug_print("[LogCache] Instance not found, creating new\n");
        s_instance = LogCache_Create();
    }
    return s_instance;
}

/**
 * 接口：销毁实例
 */
static void LogCache_destroy(LogCache* self) {
    Debug_print("[LogCache] Destroying instance\n");
    if (!self || !self->data) return;

    if (self->method->get_running(self)) {
        Debug_print("[LogCache] Stopping consumer thread\n");
        self->method->set_running(self, 0);
        SetEvent(self->data->cond);
        WaitForSingleObject(self->data->thread, INFINITE);
        CloseHandle(self->data->thread);
    }

    Debug_print("[LogCache] Freeing buffer data\n");
    size_t capacity = self->method->get_capacity(self);
    for (size_t i = 0; i < capacity; i++) {
        if (self->data->buffer[i]) {
            free(self->data->buffer[i]);
            self->data->buffer[i] = NULL;
        }
    }
    free(self->data->buffer);

    Debug_print("[LogCache] Closing sync handles\n");
    CloseHandle(self->data->mutex);
    CloseHandle(self->data->cond);

    self->data->config = NULL;

    free(self->data);
    if (self == s_instance) {
        s_instance = NULL;
    }
    free(self);
    Debug_print("[LogCache] Instance destroyed\n");
}

/**
 * 接口：添加日志到缓存（核心：调用格式化函数生成完整日志）
 */
static void LogCache_AddLog(LogCache* self, LogLevel level, const char* message, const char* file, int line) {
    Debug_print("[LogCache] Adding log: %s (level: %s, file: %s, line: %d)\n",
           message ? message : "NULL", LogLevelToString(level), file ? file : "NULL", line);

    if (!self || !message || !self->data) {
        Debug_print("[LogCache] Invalid parameters for AddLog\n");
        return;
    }

    WaitForSingleObject(self->data->mutex, INFINITE);

    // 日志级别过滤
    LogConfig* config = self->method->get_config(self);
    if (LogLevelToInt(level) < LogLevelToInt(config->method->get_log_level(config))) {
        Debug_print("[LogCache] Log level %s is below threshold, skipping\n", LogLevelToString(level));
        ReleaseMutex(self->data->mutex);
        return;
    }

    // 检查文件大小，触发滚动
    long long max_file_size = config->method->get_max_size(config);
    long long current_file_size = LogCache_get_current_file_size(self);
    if (current_file_size >= max_file_size) {
        Debug_print("[LogCache] Current file size (%lld Byte) reach threshold (%lld Byte), trigger roll\n",
               current_file_size, max_file_size);
        ReleaseMutex(self->data->mutex);
        LogCache_roll_file(self);
        WaitForSingleObject(self->data->mutex, INFINITE);
    }

    // 缓存满时移除最旧日志
    if (self->data->count == self->data->capacity) {
        Debug_print("[LogCache] Buffer full, removing oldest log\n");
        free(self->data->buffer[self->data->head]);
        self->data->buffer[self->data->head] = NULL;
        self->data->head = (self->data->head + 1) % self->data->capacity;
        self->data->count--;
    }

    // 核心：调用格式化函数，生成完整日志（替换所有占位符）
    char* full_log = LogCache_format_log(self, level, message, file, line);
    // 插入缓存
    self->data->buffer[self->data->tail] = full_log; // full_log已动态分配，后续在Flush中释放
    self->data->tail = (self->data->tail + 1) % self->data->capacity;
    self->data->count++;

    Debug_print("[LogCache] Log added successfully. Formatted log: %s\n", full_log);
    ReleaseMutex(self->data->mutex);
    SetEvent(self->data->cond);
}

/**
 * 接口：手动刷新缓存
 */
static void LogCache_Flush(LogCache* self) {
    Debug_print("[LogCache] Flushing cache\n");
    if (!self || !self->data) {
        Debug_print("[LogCache] Invalid self or data in Flush\n");
        return;
    }

    WaitForSingleObject(self->data->mutex, INFINITE);
    if (self->data->count == 0) {
        Debug_print("[LogCache] No logs to flush\n");
        ReleaseMutex(self->data->mutex);
        return;
    }

    LogConfig* cfg = self->method->get_config(self);
    LogFactory* factory = LogFactory_get_instance();
    if (!cfg || !factory) {
        Debug_print("[LogCache] Config or factory is NULL\n");
        ReleaseMutex(self->data->mutex);
        return;
    }

    LogType log_type = cfg->method->get_log_type(cfg);
    LogWriter* writer = factory->method->create_writer(factory, log_type);
    if (!writer) {
        Debug_print("[LogCache] Failed to create writer for type: %s\n", LogTypeToString(log_type));
        ReleaseMutex(self->data->mutex);
        return;
    }

    // 配置文件写入器路径
    if (log_type == File) {
        if (writer->method->set_path) {
            Debug_print("[LogCache] Setting writer path to: %s\n", self->data->current_file_path);
            writer->method->set_path(writer, self->data->current_file_path);
        }
    }

    // 拷贝缓存数据到临时数组
    size_t log_count = self->data->count;
    char** logs = (char**)malloc(sizeof(char*) * log_count);
    if (!logs) {
        Debug_print("[LogCache] Failed to allocate memory for temporary logs array\n");
        writer->method->destroy(writer);
        ReleaseMutex(self->data->mutex);
        return;
    }

    Debug_print("[LogCache] Copying %zu logs to temporary buffer\n", log_count);
    for (size_t i = 0; i < log_count; i++) {
        logs[i] = self->data->buffer[self->data->head];
        self->data->buffer[self->data->head] = NULL;
        self->data->head = (self->data->head + 1) % self->data->capacity;
    }
    self->data->count = 0;
    ReleaseMutex(self->data->mutex);

    // 写入日志
    for (size_t i = 0; i < log_count; i++) {
        if (logs[i] && writer->method->write) {
            writer->method->write(writer, logs[i]);
        }
        free(logs[i]); // 释放格式化后的日志字符串（避免内存泄漏）
    }
    free(logs);

    Debug_print("[LogCache] Flushed %zu logs successfully\n", log_count);
    if (writer->method->destroy) {
        writer->method->destroy(writer);
    }
}

/**
 * 私有：消费者线程函数
 */
static DWORD WINAPI consumer_thread(void* arg) {
    Debug_print("[LogCache] Consumer thread started\n");
    LogCache* self = (LogCache*)arg;
    if (!self || !self->data) {
        Debug_print("[LogCache] Invalid self in consumer thread\n");
        return 1;
    }

    while (self->method->get_running(self)) {
        WaitForSingleObject(self->data->cond, INFINITE);
        if (!self->method->get_running(self)) {
            break;
        }
        LogCache_Flush(self);
    }

    Debug_print("[LogCache] Consumer thread exiting\n");
    return 0;
}

/**
 * 接口：启动消费者线程
 */
static void LogCache_start_consumer(LogCache* self) {
    Debug_print("[LogCache] Starting consumer thread\n");
    if (!self || !self->data || self->method->get_running(self)) {
        Debug_print("[LogCache] Consumer thread already running or invalid parameters\n");
        return;
    }

    self->method->set_running(self, 1);
    self->data->thread = CreateThread(
        NULL, 0, consumer_thread, self, 0, NULL
    );

    if (!self->data->thread) {
        Debug_print("[LogCache] Failed to create consumer thread\n");
        self->method->set_running(self, 0);
    }
}

/**
 * 接口：停止消费者线程
 */
static void LogCache_stop_consumer(LogCache* self) {
    Debug_print("[LogCache] Stopping consumer thread\n");
    if (!self || !self->data || !self->method->get_running(self)) {
        Debug_print("[LogCache] Consumer thread not running or invalid parameters\n");
        return;
    }

    self->method->set_running(self, 0);
    SetEvent(self->data->cond);
    WaitForSingleObject(self->data->thread, INFINITE);
    CloseHandle(self->data->thread);
    self->data->thread = NULL;
    Debug_print("[LogCache] Consumer thread stopped\n");
}

// Getter/Setter 实现（不变）
static size_t LogCache_get_file_num(LogCache* self) {
    size_t num = (self && self->data) ? self->data->file_num : 0;
    Debug_print("[LogCache] Getting file_num: %zu\n", num);
    return num;
}

static void LogCache_set_file_num(LogCache* self, size_t num) {
    Debug_print("[LogCache] Setting file_num to: %zu\n", num);
    if (self && self->data) {
        self->data->file_num = num;
    }
}

static size_t LogCache_get_capacity(LogCache* self) {
    size_t capacity = (self && self->data) ? self->data->capacity : 0;
    Debug_print("[LogCache] Getting capacity: %zu\n", capacity);
    return capacity;
}

static size_t LogCache_get_count(LogCache* self) {
    size_t count = (self && self->data) ? self->data->count : 0;
    Debug_print("[LogCache] Getting count: %zu\n", count);
    return count;
}

static int LogCache_get_running(LogCache* self) {
    int running = (self && self->data) ? self->data->running : 0;
    Debug_print("[LogCache] Getting running status: %d\n", running);
    return running;
}

static void LogCache_set_running(LogCache* self, int running) {
    Debug_print("[LogCache] Setting running status to: %d\n", running);
    if (self && self->data) {
        self->data->running = running;
    }
}

static LogConfig* LogCache_get_config(LogCache* self) {
    LogConfig* config = (self && self->data) ? self->data->config : NULL;
    Debug_print("[LogCache] Getting config: %p\n", (void*)config);
    return config;
}

static void LogCache_set_config(LogCache* self, LogConfig* config) {
    Debug_print("[LogCache] Setting config to: %p\n", (void*)config);
    if (self && self->data) {
        self->data->config = config;
    }
}