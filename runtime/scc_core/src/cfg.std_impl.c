#ifdef _MSC_VER
#define _CRT_SECURE_NO_WARNINGS
#endif

#include <scc_core_impl.h>
#define __SCC_LOG_IMPORT_SRC__
#define log_snprintf scc_snprintf
#define log_printf scc_printf
#define log_exit scc_exit
#include <log.h>

#include <ctype.h>
#include <stdarg.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

/* ====== 内存管理核心接口实现 ====== */

void *scc_malloc(usize size) { return malloc(size); }

void *scc_calloc(usize count, usize size) { return calloc(count, size); }

void *scc_realloc(void *ptr, usize new_size) { return realloc(ptr, new_size); }

void scc_free(void *ptr) { free(ptr); }

/* ====== 文件系统核心接口实现 ====== */

static const char *get_file_mode_string(scc_fmode_t mode) {
    switch (mode) {
    case SCC_FILE_READ:
        return "rb";
    case SCC_FILE_WRITE:
        return "wb";
    case SCC_FILE_APPEND:
        return "ab";
    default:
        return "rb";
    }
}

scc_file_t scc_fopen(const char *path, scc_fmode_t mode) {
    const char *mode_str = get_file_mode_string(mode);
    return (scc_file_t)fopen(path, mode_str);
}

void scc_fclose(scc_file_t file) {
    if (file) {
        fclose((FILE *)file);
    }
}

usize scc_fread(scc_file_t file, void *buffer, usize size) {
    if (!file || !buffer)
        return 0;
    return fread(buffer, 1, size, (FILE *)file);
}

usize scc_fwrite(scc_file_t file, const void *buffer, usize size) {
    if (!file || !buffer)
        return 0;
    return fwrite(buffer, 1, size, (FILE *)file);
}

cbool scc_fexists(const char *path) {
    scc_file_t fp = scc_fopen(path, SCC_FILE_READ);
    if (!fp)
        return false;
    scc_fclose(fp);
    return true;
}

/* ====== 输入输出核心接口实现 ====== */

void scc_snprintf(char *buf, usize size, const char *format, ...) {
    va_list args;
    va_start(args, format);
    vsnprintf(buf, size, format, args); // NOLINT
    va_end(args);
}

void scc_printf(const char *format, ...) {
    va_list args;
    va_start(args, format);
    vfprintf(stdout, format, args);
    va_end(args);
}

void scc_eprintf(const char *format, ...) {
    va_list args;
    va_start(args, format);
    vfprintf(stderr, format, args);
    va_end(args);
}

/* ====== 系统核心接口实现 ====== */

void scc_exit(int code) { exit(code); }
