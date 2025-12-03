#pragma once

#include "Debug.h"

struct LogWriter;
typedef struct LogWriter LogWriter;

struct LogWriterMethod;
typedef struct LogWriterMethod LogWriterMethod;

struct LogWriter {
    LogWriterMethod* method;
};

struct LogWriterMethod {
    void (*set_path)(LogWriter* self, const char* path);
    void (*write)(LogWriter* self, const char* message);
    void (*destroy)(LogWriter* self);
};

LogWriter* LogWriter_create(void);