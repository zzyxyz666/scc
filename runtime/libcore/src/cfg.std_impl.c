#ifdef _MSC_VER
#define _CRT_SECURE_NO_WARNINGS
#endif

#include <core_impl.h>
#define __SMCC_LOG_IMPORT_SRC__
#define log_snprintf    smcc_snprintf
#define log_printf      smcc_printf
#define log_exit        smcc_exit
#include <log.h>

#include <stdio.h>
#include <stdlib.h>
#include <stdarg.h>
#include <string.h>

/* ====== 内存管理核心接口实现 ====== */

void* smcc_malloc(usize size) {
    return malloc(size);
}

void* smcc_calloc(usize count, usize size) {
    return calloc(count, size);
}

void* smcc_realloc(void *ptr, usize new_size) {
    return realloc(ptr, new_size);
}

void smcc_free(void *ptr) {
    free(ptr);
}

/* ====== 文件系统核心接口实现 ====== */

static const char* get_file_mode_string(smcc_file_mode_t mode) {
    switch (mode) {
        case SMCC_FILE_READ:  return "rb";
        case SMCC_FILE_WRITE: return "wb";
        case SMCC_FILE_APPEND: return "ab";
        default:              return "rb";
    }
}

smcc_file_t smcc_fopen(const char *path, smcc_file_mode_t mode) {
    const char* mode_str = get_file_mode_string(mode);
    return (smcc_file_t)fopen(path, mode_str);
}

void smcc_fclose(smcc_file_t file) {
    if (file) {
        fclose((FILE*)file);
    }
}

usize smcc_fread(smcc_file_t file, void *buffer, usize size) {
    if (!file || !buffer) return 0;
    return fread(buffer, 1, size, (FILE*)file);
}

usize smcc_fwrite(smcc_file_t file, const void *buffer, usize size) {
    if (!file || !buffer) return 0;
    return fwrite(buffer, 1, size, (FILE*)file);
}

cbool smcc_fexists(const char *path) {
    smcc_file_t fp = smcc_fopen(path, SMCC_FILE_READ);
    if (!fp) return false;
    smcc_fclose(fp);
    return true;
}

/* ====== 输入输出核心接口实现 ====== */

void smcc_snprintf(char *buf, usize size, const char *format, ...) {
    va_list args;
    va_start(args, format);
    vsnprintf(buf, size, format, args); // NOLINT
    va_end(args);
}

void smcc_printf(const char *format, ...) {
    va_list args;
    va_start(args, format);
    vfprintf(stdout, format, args);
    va_end(args);
}

void smcc_eprintf(const char *format, ...) {
    va_list args;
    va_start(args, format);
    vfprintf(stderr, format, args);
    va_end(args);
}

/* ====== 系统核心接口实现 ====== */

void smcc_exit(int code) {
    exit(code);
}