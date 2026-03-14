#ifdef _MSC_VER
#define _CRT_SECURE_NO_WARNINGS
#endif

#include <scc_core_pal.h>

#include <ctype.h>
#include <stdarg.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#ifdef __SCC__ // FIXME it will be remove
typedef void *FILE;
#endif

void *scc_pal_malloc(size_t size) { return malloc(size); }

void *scc_pal_calloc(size_t count, size_t size) { return calloc(count, size); }

void *scc_pal_realloc(void *ptr, size_t new_size) {
    return realloc(ptr, new_size);
}

void scc_pal_free(void *ptr) { free(ptr); }

scc_pal_file_t scc_pal_fopen(const char *path, scc_pal_fmode_t mode) {
    switch (mode) {
    case SCC_FILE_PAL_READ:
        return fopen(path, "rb");
    case SCC_FILE_PAL_WRITE:
        return fopen(path, "wb");
    case SCC_FILE_PAL_APPEND:
        return fopen(path, "ab");
    default:
        return (scc_pal_file_t)0;
    }
}

void scc_pal_fclose(scc_pal_file_t file) {
    if (file) {
        fclose((FILE *)file);
    }
}

size_t scc_pal_fread(scc_pal_file_t file, void *buffer, size_t size) {
    if (!file || !buffer)
        return 0;
    return fread(buffer, 1, size, (FILE *)file);
}

size_t scc_pal_fwrite(scc_pal_file_t file, const void *buffer, size_t size) {
    return fwrite(buffer, 1, size, (FILE *)file);
}

size_t scc_pal_ftell(scc_pal_file_t f) { return ftell((FILE *)f); }

size_t scc_pal_fseek(scc_pal_file_t f, size_t offset,
                     enum scc_pal_seek_type whence) {
    int whence_val = 0;
    switch (whence) {
    case SCC_SEEK_PAL_CUR:
        whence_val = SEEK_CUR;
        break;
    case SCC_SEEK_PAL_END:
        whence_val = SEEK_END;
        break;
    case SCC_SEEK_PAL_SET:
        whence_val = SEEK_SET;
        break;
    }
    return fseek(f, offset, whence_val);
}

void scc_pal_exit(int code) { exit(code); }

void scc_pal_abort() { abort(); }

void scc_pal_putchar(char c) { putchar(c); }

void scc_pal_eputchar(char c) { fputc(c, stderr); }

void scc_pal_write(const char *data, size_t len) {
    int res = fputs(data, stdout);
    (void)len; // FIXME maybe using len to check return value
    if (res != 0) {
        fprintf(stderr, "\nError writing to stdout [%d]\n", res);
        scc_pal_exit(1);
    }
}

void scc_pal_ewrite(const char *data, size_t len) {
    int res = fputs(data, stderr);
    (void)len; // FIXME maybe using len to check return value
    if (res != 0) {
        fprintf(stderr, "\nError writing to stderr [%d]\n", res);
        scc_pal_exit(1);
    }
}
