#include "../include/Debug.h"
#include "../include/LogFactory.h"
#include "../include/LogFileWriter.h"
#include "../include/LogConsoleWriter.h"
#include "../include/LogWriter.h"
#include <stdlib.h>
#include <stdio.h>

static LogFactory* s_instance = NULL;

static LogWriter* LogFactory_create_writer(LogFactory* self, LogType type) {
    Debug_print("[LogFactory] Creating writer for type: %s\n", LogTypeToString(type));
    (void)self;

    switch (type) {
    case File: {
        LogWriter* writer = (LogWriter*)LogFileWriter_create();
        Debug_print("[LogFactory] Created File writer: %p\n", (void*)writer);
        return writer;
    }
    case Console: {
        LogWriter* writer = (LogWriter*)LogConsoleWriter_create();
        Debug_print("[LogFactory] Created Console writer: %p\n", (void*)writer);
        return writer;
    }
    default:
        Debug_print("[LogFactory] Unknown LogType, returning NULL\n");
        return NULL;
    }
}

static struct LogFactoryMethod s_methods = {
    .create_writer = LogFactory_create_writer
};

static struct LogFactory* LogFactory_create(void) {
    Debug_print("[LogFactory] Creating instance\n");
    struct LogFactory* self = (struct LogFactory*)malloc(sizeof(struct LogFactory));
    if (!self) {
        Debug_print("[LogFactory] Failed to allocate memory\n");
        return NULL;
    }
    self->method = &s_methods;
    Debug_print("[LogFactory] Instance created\n");
    return self;
}

LogFactory* LogFactory_get_instance(void) {
    Debug_print("[LogFactory] Getting instance\n");
    if (s_instance == NULL) {
        Debug_print("[LogFactory] Instance not found, creating new\n");
        s_instance = LogFactory_create();
    }
    Debug_print("[LogFactory] Returning instance: %p\n", (void*)s_instance);
    return s_instance;
}