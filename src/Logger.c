#include "../include/Debug.h"
#include "../include/Logger.h"
#include "../include/LogCache.h"
#include <stdarg.h>
#include <stdio.h>

static Logger* s_instance = NULL;

static Logger* Logger_get_instance_impl(void);
static void Logger_destroy(Logger* self);
static void Logger_Log(Logger* self, LogLevel level, const char* message, const char* file, int line);

static LoggerMethod s_methods = {
    .get_instance = Logger_get_instance_impl,
    .destroy = Logger_destroy,
    .Log = Logger_Log
};

static Logger* Logger_Create(void) {
    Debug_print("[Logger] Creating instance\n");
    Logger* self = (Logger*)malloc(sizeof(Logger));
    if (!self) {
        Debug_print("[Logger] Failed to allocate memory\n");
        return NULL;
    }
    self->method = &s_methods;
    Debug_print("[Logger] Instance created\n");
    return self;
}

static Logger* Logger_get_instance_impl(void) {
    Debug_print("[Logger] Getting instance\n");
    if (!s_instance) {
        Debug_print("[Logger] Instance not found, creating new\n");
        s_instance = Logger_Create();
        Debug_print("[Logger] Starting LogCache consumer\n");
        LogCache_get_instance()->method->start_consumer(LogCache_get_instance());
    }
    return s_instance;
}

static void Logger_destroy(Logger* self) {
    Debug_print("[Logger] Destroying instance\n");
    if (self == s_instance) {
        s_instance = NULL;
    }
    free(self);
    Debug_print("[Logger] Instance destroyed\n");
}

static void Logger_Log(Logger* self, LogLevel level, const char* message, const char* file, int line) {
    Debug_print("[Logger] Logging (level: %s, file: %s, line: %d): %s\n",
           LogLevelToString(level), file, line, message);
    LogCache_get_instance()->method->AddLog(LogCache_get_instance(), level, message, file, line);
}

void Logger_LogV(LogLevel level, const char* file, int line, const char* format, ...) {
    Debug_print("[Logger] LogV (level: %s, file: %s, line: %d)\n",
           LogLevelToString(level), file, line);
    if (!format || !file) {
        Debug_print("[Logger] Invalid parameters (format or file is NULL)\n");
        return;
    }

    va_list args;
    va_start(args, format);

    va_list args_copy;
    va_copy(args_copy, args);
    int len = vsnprintf(NULL, 0, format, args_copy);
    va_end(args_copy);

    if (len < 0) {
        Debug_print("[Logger] vsnprintf failed to calculate length\n");
        va_end(args);
        return;
    }

    char* msg = (char*)malloc((size_t)len + 1);
    if (!msg) {
        Debug_print("[Logger] Failed to allocate memory for message\n");
        va_end(args);
        return;
    }

    vsnprintf(msg, (size_t)len + 1, format, args);
    va_end(args);

    Logger_get_instance()->method->Log(Logger_get_instance(), level, msg, file, line);
    free(msg);
    Debug_print("[Logger] LogV completed\n");
}

Logger* Logger_get_instance(void) {
    return Logger_get_instance_impl();
}