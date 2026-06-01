// IMPLEMENT
#include <scc_printf/printf.c>

#include <scc_core_impl.h>
#define __SCC_LOG_IMPL_IMPORT_SRC__
#include <scc_core_log.h>

void *__scc_malloc(size_t size) {
    void *p = scc_pal_malloc(size);
    if (!p) {
        LOG_FATAL("__scc_malloc: allocation failed (%zu bytes)", size);
    }
    return p;
}

void *__scc_calloc(size_t count, size_t size) {
    void *p = scc_pal_calloc(count, size);
    if (!p) {
        LOG_FATAL("__scc_calloc: allocation failed (%zu x %zu)", count, size);
    }
    return p;
}

void *__scc_realloc(void *ptr, size_t new_size) {
    void *p = scc_pal_realloc(ptr, new_size);
    if (!p) {
        LOG_FATAL("__scc_realloc: allocation failed (%zu bytes)", new_size);
    }
    return p;
}

void putchar_(char ch) {
    (void)ch;
    LOG_FATAL("you can't use printf.c directly");
}

scc_file_t scc_fopen(const char *path, scc_fmode_t mode) {
    return scc_pal_fopen(path, (scc_pal_fmode_t)mode); // FIXME
}

void scc_fclose(scc_file_t file) {
    if (file == scc_stdout || file == scc_stderr) {
        return;
    } else {
        scc_pal_fclose(file);
    }
}

usize scc_fsize(scc_file_t file) {
    if (scc_pal_fseek(file, 0, SCC_SEEK_PAL_END) != 0) {
        LOG_ERROR("fseek failed");
        return 0;
    }
    size_t fsize = scc_pal_ftell(file);
    if (scc_pal_fseek(file, 0, SCC_SEEK_PAL_SET)) {
        LOG_ERROR("fseek failed");
        return 0;
    }
    return fsize;
}

usize scc_fread(scc_file_t file, void *buffer, usize size) {
    return scc_pal_fread(file, buffer, size);
}

usize scc_fwrite(scc_file_t file, const void *buf, usize size) {
    if (file == scc_stdout) {
        scc_pal_write(buf, size);
        return size;
    } else if (file == scc_stderr) {
        scc_pal_ewrite(buf, size);
        return size;
    } else {
        return scc_pal_fwrite(file, buf, size);
    }
}

cbool scc_fexists(const char *path) {
    scc_file_t fp = scc_fopen(path, SCC_FILE_READ);
    if (!fp)
        return false;
    scc_fclose(fp);
    return true;
}

int scc_printf(const char *format, ...) {
    int ret = 0;
    va_list args;
    va_start(args, format);
    ret = scc_vfprintf((scc_file_t)scc_stdout, format, args);
    va_end(args);
    return ret;
}

int scc_eprintf(const char *format, ...) {
    int ret = 0;
    va_list args;
    va_start(args, format);
    ret = scc_vfprintf((scc_file_t)scc_stderr, format, args);
    va_end(args);
    return ret;
}

int scc_fprintf(scc_file_t file, const char *format, ...) {
    int ret = 0;
    va_list args;
    va_start(args, format);
    ret = scc_vfprintf(file, format, args);
    va_end(args);
    return ret;
}

int scc_vfprintf(scc_file_t file, const char *format, va_list args) {
    va_list args_copy;
    va_copy(args_copy, args);

    int required_size = vsnprintf_(nullptr, 0, format, args_copy);
    va_end(args_copy);

    if (required_size < 0)
        return -1;

    char *buf = nullptr;
    char stack_buf[4096]; // 移到外部，作用域为整个函数
    int size = 0;

    if (required_size < 4096) {
        size = vsnprintf_(stack_buf, sizeof(stack_buf), format, args);
        buf = stack_buf;
    } else {
        buf = scc_pal_malloc(required_size + 1);
        if (!buf)
            return -1;
        size = vsnprintf_(buf, required_size + 1, format, args);
    }

    // 输出处理（现在 buf 始终有效）
    if (file == scc_stdout) {
        scc_pal_write(buf, size);
    } else if (file == scc_stderr) {
        scc_pal_ewrite(buf, size);
    } else {
        scc_pal_fwrite(file, buf, size);
    }

    if (required_size >= 4096 && buf) {
        scc_pal_free(buf);
    }

    return size;
}
int scc_snprintf(char *buff, usize buff_size, const char *fmt, ...) {
    int ret;
    va_list args;
    va_start(args, fmt);
    ret = vsnprintf_(buff, buff_size, fmt, args);
    va_end(args);
    return ret;
}

int scc_vsnprintf(char *buff, usize buff_size, const char *fmt, va_list args) {
    return vsnprintf_(buff, buff_size, fmt, args);
}
