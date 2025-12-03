#pragma once

#include "LogEnum.h"
#include "Debug.h"

struct LogWriter;
typedef struct LogWriter LogWriter;

struct LogFactory;
typedef struct LogFactory LogFactory;

struct LogFactoryMethod {
    LogWriter* (*create_writer)(struct LogFactory* self, LogType type);
};

struct LogFactory {
    struct LogFactoryMethod* method;
};

struct LogFactory* LogFactory_get_instance(void);