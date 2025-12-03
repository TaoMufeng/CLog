#include "../include/Debug.h"
#include "../include/LogWriter.h"
#include <stdlib.h>
#include <stdio.h>

static void LogWriter_set_path(LogWriter* self, const char* path);
static void LogWriter_write(LogWriter* self, const char* message);
static void LogWriter_destroy(LogWriter* self);

static LogWriterMethod s_methods = {
    .set_path = LogWriter_set_path,
    .write = LogWriter_write,
    .destroy = LogWriter_destroy
};

static void LogWriter_set_path(LogWriter* self, const char* path) {
    Debug_print("[LogWriter] Base set_path called (path: %s)\n", path ? path : "NULL");
    (void)self;
    (void)path;
}

static void LogWriter_write(LogWriter* self, const char* message) {
    Debug_print("[LogWriter] Base write called (message: %s)\n", message ? message : "NULL");
    (void)self;
    (void)message;
}

static void LogWriter_destroy(LogWriter* self) {
    Debug_print("[LogWriter] Base destroy called\n");
    if (self) {
        free(self);
    }
    Debug_print("[LogWriter] Base instance destroyed\n");
}

LogWriter* LogWriter_create(void) {
    Debug_print("[LogWriter] Creating base instance\n");
    LogWriter* self = (LogWriter*)malloc(sizeof(LogWriter));
    if (!self) {
        Debug_print("[LogWriter] Failed to allocate memory\n");
        return NULL;
    }
    self->method = &s_methods;
    Debug_print("[LogWriter] Base instance created\n");
    return self;
}