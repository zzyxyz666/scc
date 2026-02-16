#ifndef __SCC_CORE_IMPL_H__
#define __SCC_CORE_IMPL_H__

#include "scc_core_type.h"

void *scc_malloc(usize size);
void *scc_calloc(usize count, usize size);
void *scc_realloc(void *ptr, usize new_size);
void scc_free(void *ptr);

typedef struct scc_file *scc_file_t;

typedef enum {
    SCC_FILE_READ,  /* 读取源文件、头文件 */
    SCC_FILE_WRITE, /* 写入目标文件、汇编文件 */
    SCC_FILE_APPEND /* 日志、调试输出 */
} scc_fmode_t;

scc_file_t scc_fopen(const char *path, scc_fmode_t mode);
void scc_fclose(scc_file_t file);
usize scc_fsize(scc_file_t file);
usize scc_fread(scc_file_t file, void *buffer, usize size);
usize scc_fwrite(scc_file_t file, const void *buffer, usize size);
cbool scc_fexists(const char *path);

#include "printf/printf.h"
#define scc_snprintf snprintf_
#define scc_vsnprintf vsnprintf_
#ifdef __SCC_CORE_FMT_IMPL__
#include "printf/printf.c"
#endif

/* 标准输出 - 用于编译进度、结果 */
void scc_printf(const char *format, ...);

/* 错误输出 - 用于错误信息、警告 */
void scc_eprintf(const char *format, ...);

/* 程序控制 */
void scc_exit(int code);

#endif /* __SCC_CORE_IMPL_H__ */
