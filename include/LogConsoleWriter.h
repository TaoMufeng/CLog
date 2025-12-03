#pragma once
#include "LogWriter.h"
#include "Debug.h"

struct LogConsoleWriter {
    LogWriter base; // 基类放最前面
};

struct LogConsoleWriter* LogConsoleWriter_create(void);