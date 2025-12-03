#include "../include/Debug.h"
#include "../include/LogConsoleWriter.h"
#include <stdio.h>
#include <stdlib.h>

static void LogConsoleWriter_set_path(LogWriter* self, const char* path);
static void LogConsoleWriter_write(LogWriter* self, const char* message);
static void LogConsoleWriter_destroy(LogWriter* self);

static LogWriterMethod s_methods = {
    .set_path = LogConsoleWriter_set_path,
    .write = LogConsoleWriter_write,
    .destroy = LogConsoleWriter_destroy
};

static void LogConsoleWriter_set_path(LogWriter* self, const char* path) {
    Debug_print("[LogConsoleWriter] set_path called (ignored, path: %s)\n", path ? path : "NULL");
    (void)self;
    (void)path;
}

static void LogConsoleWriter_write(LogWriter* self, const char* message) {
    (void)self;
    if (message) {
        printf("%s\n", message);
        Debug_print("[LogConsoleWriter] Wrote to console: %s\n", message);
    } else {
        Debug_print("[LogConsoleWriter] Null message, nothing to write\n");
    }
}

static void LogConsoleWriter_destroy(LogWriter* self) {
    Debug_print("[LogConsoleWriter] Destroying instance\n");
    free(self);
    Debug_print("[LogConsoleWriter] Instance destroyed\n");
}

struct LogConsoleWriter* LogConsoleWriter_create(void) {
    Debug_print("[LogConsoleWriter] Creating instance\n");
    struct LogConsoleWriter* self = (struct LogConsoleWriter*)malloc(sizeof(struct LogConsoleWriter));
    if (!self) {
        Debug_print("[LogConsoleWriter] Failed to allocate memory\n");
        return NULL;
    }
    self->base.method = &s_methods;
    Debug_print("[LogConsoleWriter] Instance created\n");
    return self;
}