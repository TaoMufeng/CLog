#pragma once
#include <stdio.h>

#include "LogWriter.h"
#include "Debug.h"

struct LogFileWriter {
    LogWriter base; // 基类放最前面
    FILE* fp;
    char* path;
};

struct LogFileWriter* LogFileWriter_create(void);