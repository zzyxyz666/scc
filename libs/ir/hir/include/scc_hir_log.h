#ifndef __SCC_HIR_LOG_H__
#define __SCC_HIR_LOG_H__

typedef struct logger logger_t;
extern logger_t __scc_hir_log;
extern logger_t __scc_hir_user;

#define SCC_LOG_HANDLER &__scc_hir_user
#define LOG_DEFAULT_HANDLER &__scc_hir_log
#include <scc_log.h>

#ifdef __SCC_HIR_LOG_IMPL__
logger_t __scc_hir_log = {
    .name = "hir",
    .level = LOG_LEVEL_ALL,
    .handler = log_default_handler,
};

logger_t __scc_hir_user = {
    .name = "hir",
    .level = LOG_LEVEL_ALL,
    .user_handler = scc_log_handler,
};
#endif

#endif
