#ifndef __SCC_CORE_IMPL_H__
#define __SCC_CORE_IMPL_H__

#include "scc_core_pal.h"
#include "scc_core_type.h"

void *__scc_malloc(size_t size);
void *__scc_calloc(size_t count, size_t size);
void *__scc_realloc(void *ptr, size_t new_size);
#define scc_malloc __scc_malloc
#define scc_calloc __scc_calloc
#define scc_realloc __scc_realloc
#define scc_free scc_pal_free
#define scc_exit scc_pal_exit
#define scc_abort scc_pal_abort

typedef void *scc_file_t;
typedef enum {
    SCC_FILE_READ,
    SCC_FILE_WRITE,
    SCC_FILE_APPEND,
} scc_fmode_t;
#define scc_stdout ((scc_file_t)1)
#define scc_stderr ((scc_file_t)2)
scc_file_t scc_fopen(const char *path, scc_fmode_t mode);
void scc_fclose(scc_file_t file);
usize scc_fsize(scc_file_t file);
usize scc_fread(scc_file_t file, void *buffer, usize size);
usize scc_fwrite(scc_file_t file, const void *buffer, usize size);
cbool scc_fexists(const char *path);

int scc_printf(const char *format, ...);
int scc_eprintf(const char *format, ...);
int scc_fprintf(scc_file_t file, const char *format, ...);
int scc_vfprintf(scc_file_t file, const char *format, va_list args);
int scc_snprintf(char *buff, usize buff_size, const char *fmt, ...);
int scc_vsnprintf(char *buff, usize buff_size, const char *fmt, va_list args);

#endif /* __SCC_CORE_IMPL_H__ */
