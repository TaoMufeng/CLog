#include "../include/Debug.h"
#include "../include/LogUtil.h"
#include <stdlib.h>
#include <string.h>
#include <stdio.h>

char* util_replace(const char* str, const char* old_sub, const char* new_sub) {
    Debug_print("[LogUtil] Replacing '%s' with '%s' in '%s'\n", old_sub, new_sub, str);
    if (!str || !old_sub || !new_sub) {
        Debug_print("[LogUtil] Invalid parameters (str/old_sub/new_sub is NULL)\n");
        return NULL;
    }

    const char* pos = strstr(str, old_sub);
    if (!pos) {
        Debug_print("[LogUtil] No match found, returning copy of original\n");
        return strdup(str);
    }

    size_t len = strlen(str) - strlen(old_sub) + strlen(new_sub) + 1;
    char* result = (char*)malloc(len);
    if (!result) {
        Debug_print("[LogUtil] Failed to allocate memory for result\n");
        return NULL;
    }

    memcpy(result, str, pos - str);
    memcpy(result + (pos - str), new_sub, strlen(new_sub));
    strcpy(result + (pos - str) + strlen(new_sub), pos + strlen(old_sub));
    Debug_print("[LogUtil] Replacement result: '%s'\n", result);
    return result;
}

bool util_file_exists(const char* path) {
    Debug_print("[LogUtil] Checking if file exists: %s\n", path);
    FILE* f = fopen(path, "r");
    if (f) {
        fclose(f);
        Debug_print("[LogUtil] File exists\n");
        return true;
    }
    Debug_print("[LogUtil] File does not exist\n");
    return false;
}

long long util_get_file_size(const char* path) {
    Debug_print("[LogUtil] Getting size of file: %s\n", path);
    FILE* f = fopen(path, "r");
    if (!f) {
        Debug_print("[LogUtil] Failed to open file, returning 0\n");
        return 0;
    }

    fseek(f, 0, SEEK_END);
    long long size = ftell(f);
    fclose(f);
    Debug_print("[LogUtil] File size: %lld bytes\n", size);
    return size;
}