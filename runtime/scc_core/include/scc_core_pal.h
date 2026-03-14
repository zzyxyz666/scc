#ifndef __SCC_CORE_PAL_H__
#define __SCC_CORE_PAL_H__
// PAL, platform abstraction layer

#include <stddef.h>

/* Memory */

// Required
void *scc_pal_malloc(size_t size);
void *scc_pal_calloc(size_t count, size_t size);
void *scc_pal_realloc(void *ptr, size_t new_size);
void scc_pal_free(void *ptr);

/* Exit */

// Required
void scc_pal_exit(int code);

// Option
void scc_pal_abort();

/* IO */

// Required
void scc_pal_putchar(char c);

// Option
void scc_pal_eputchar(char c);

// Option
void scc_pal_write(const char *data, size_t len);

// Option
void scc_pal_ewrite(const char *data, size_t len);

/* File */

typedef void *scc_pal_file_t;
typedef enum {
    SCC_FILE_PAL_READ,
    SCC_FILE_PAL_WRITE,
    SCC_FILE_PAL_APPEND,
} scc_pal_fmode_t;
scc_pal_file_t scc_pal_fopen(const char *path, scc_pal_fmode_t mode);
void scc_pal_fclose(scc_pal_file_t f);
size_t scc_pal_fread(scc_pal_file_t f, void *buf, size_t size);
size_t scc_pal_fwrite(scc_pal_file_t f, const void *buf, size_t size);
size_t scc_pal_ftell(scc_pal_file_t f);
enum scc_pal_seek_type {
    SCC_SEEK_PAL_CUR,
    SCC_SEEK_PAL_END,
    SCC_SEEK_PAL_SET,
};
size_t scc_pal_fseek(scc_pal_file_t f, size_t offset,
                     enum scc_pal_seek_type whence);

#endif /* __SCC_CORE_PAL_H__ */
