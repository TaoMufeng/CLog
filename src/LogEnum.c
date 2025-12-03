#include "../include/LogConsoleWriter.h"
#include "../include/LogEnum.h"
#include <string.h>
#include <stdio.h>

const char* LogLevelToString(LogLevel level) {
    const char* result;
    switch (level) {
        case Debug: result = "Debug"; break;
        case Info: result = "Info"; break;
        case Warn: result = "Warn"; break;
        case Error: result = "Error"; break;
        case Fatal: result = "Fatal"; break;
        default: result = "Unknown"; break;
    }
    Debug_print("[LogEnum] Level %d -> %s\n", level, result);
    return result;
}

LogLevel LogLevelFromString(const char* level) {
    LogLevel result = Debug;
    if (strcmp(level, "Debug") == 0) result = Debug;
    else if (strcmp(level, "Info") == 0) result = Info;
    else if (strcmp(level, "Warn") == 0) result = Warn;
    else if (strcmp(level, "Error") == 0) result = Error;
    else if (strcmp(level, "Fatal") == 0) result = Fatal;
    Debug_print("[LogEnum] String %s -> Level %d\n", level, result);
    return result;
}

int LogLevelToInt(LogLevel level) {
    int result;
    switch (level) {
        case Debug: result = 0; break;
        case Info: result = 1; break;
        case Warn: result = 2; break;
        case Error: result = 3; break;
        case Fatal: result = 4; break;
        default: result = -1; break;
    }
    Debug_print("[LogEnum] Level %d -> Int %d\n", level, result);
    return result;
}

const char* LogTypeToString(LogType type) {
    const char* result;
    switch (type) {
        case Console: result = "Console"; break;
        case File: result = "File"; break;
        case Both: result = "Both"; break;
        default: result = "Unknown"; break;
    }
    Debug_print("[LogEnum] Type %d -> %s\n", type, result);
    return result;
}

LogType LogTypeFromString(const char* type) {
    LogType result = Console;
    if (strcmp(type, "Console") == 0) result = Console;
    else if (strcmp(type, "File") == 0) result = File;
    else if (strcmp(type, "Both") == 0) result = Both;
    Debug_print("[LogEnum] String %s -> Type %d\n", type, result);
    return result;
}

int LogTypeToInt(LogType type) {
    int result = (int)type;
    Debug_print("[LogEnum] Type %d -> Int %d\n", type, result);
    return result;
}