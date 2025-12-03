#pragma once

#include "Debug.h"

enum LogLevel {
    Debug = 0,
    Info,
    Warn,
    Error,
    Fatal
};

enum LogType {
    Console = 0,
    File,
    Both
};

typedef enum LogType LogType;
typedef enum LogLevel LogLevel;

const char * LogLevelToString(LogLevel level);
LogLevel LogLevelFromString(const char * level);
int LogLevelToInt(LogLevel level);

const char * LogTypeToString(LogType type);
LogType LogTypeFromString(const char * type);
int LogTypeToInt(LogType type);
