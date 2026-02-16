#ifdef _MSC_VER
#define _CRT_SECURE_NO_WARNINGS
#endif

#define __SCC_CORE_FMT_IMPL__
#include <scc_core_impl.h>
#define __SCC_LOG_IMPL_IMPORT_SRC__
#define log_vsnprintf vsnprintf_
#define log_puts(str) scc_printf("%s", str)
#define log_exit scc_exit
#include <log.h>

#include <ctype.h>
#include <stdarg.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

void putchar_(char c) { putchar(c); }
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

usize scc_fsize(scc_file_t file) {
    FILE *fp = (FILE *)file;
    if (fseek(fp, 0, SEEK_END) != 0) {
        perror("fseek failed");
        return 0;
    }
    usize fsize = ftell(fp);
    if (fseek(fp, 0, SEEK_SET)) {
        perror("fseek failed");
        return 0;
    }
    return fsize;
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
