#include "../include/Debug.h"
#include "../include/LogFileWriter.h"
#include <stdlib.h>
#include <string.h>
#include <stdio.h>

static void LogFileWriter_set_path(LogWriter* self, const char* path);
static void LogFileWriter_write(LogWriter* self, const char* message);
static void LogFileWriter_destroy(LogWriter* self);

static LogWriterMethod s_methods = {
    .set_path = LogFileWriter_set_path,
    .write = LogFileWriter_write,
    .destroy = LogFileWriter_destroy
};

struct LogFileWriter* LogFileWriter_create(void) {
    Debug_print("[LogFileWriter] Creating instance\n");
    struct LogFileWriter* self = (struct LogFileWriter*)malloc(sizeof(struct LogFileWriter));
    if (!self) {
        Debug_print("[LogFileWriter] Failed to allocate memory\n");
        return NULL;
    }
    self->base.method = &s_methods;
    self->fp = NULL;
    self->path = NULL;
    Debug_print("[LogFileWriter] Instance created\n");
    return self;
}

static void LogFileWriter_set_path(LogWriter* self, const char* path) {
    struct LogFileWriter* me = (struct LogFileWriter*)self;
    Debug_print("[LogFileWriter] Setting path to: %s\n", path ? path : "NULL");

    if (me->path) {
        Debug_print("[LogFileWriter] Freeing old path: %s\n", me->path);
        free(me->path);
    }
    me->path = path ? strdup(path) : NULL;

    if (me->fp) {
        Debug_print("[LogFileWriter] Closing Closing existing file handle\n");
        fclose(me->fp);
        me->fp = NULL;
    }
    if (me->path) {
        me->fp = fopen(me->path, "a");
        if (me->fp) {
            Debug_print("[LogFileWriter] Opened file: %s\n", me->path);
        } else {
            Debug_print("[LogFileWriter] Failed to open file: %s\n", me->path);
        }
    }
}

static void LogFileWriter_write(LogWriter* self, const char* message) {
    struct LogFileWriter* me = (struct LogFileWriter*)self;
    if (me->fp) {
        fprintf(me->fp, "%s\n", message);
        fflush(me->fp);
        Debug_print("[LogFileWriter] Wrote to file: %s\n", message);
    } else {
        Debug_print("[LogFileWriter] File handle is NULL, cannot write: %s\n", message);
    }
}

static void LogFileWriter_destroy(LogWriter* self) {
    struct LogFileWriter* me = (struct LogFileWriter*)self;
    Debug_print("[LogFileWriter] Destroying instance\n");
    if (me->path) {
        Debug_print("[LogFileWriter] Freeing path: %s\n", me->path);
        free(me->path);
    }
    if (me->fp) {
        Debug_print("[LogFileWriter] Closing file handle\n");
        fclose(me->fp);
    }
    free(me);
    Debug_print("[LogFileWriter] Instance destroyed\n");
}