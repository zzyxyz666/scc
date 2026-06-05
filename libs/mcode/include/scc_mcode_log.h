#ifndef __SCC_MCODE_LOG_H__
#define __SCC_MCODE_LOG_H__

typedef struct logger logger_t;
extern logger_t __scc_mcode_log;
extern logger_t __scc_mcode_user;

#define SCC_LOG_HANDLER &__scc_mcode_user
#define LOG_DEFAULT_HANDLER &__scc_mcode_log
#include <scc_log.h>

#ifdef __SCC_MCODE_LOG_IMPL__
logger_t __scc_mcode_log = {
    .name = "mcode",
    .level = LOG_LEVEL_ALL,
    .handler = log_default_handler,
};

logger_t __scc_mcode_user = {
    .name = "mcode",
    .level = LOG_LEVEL_ALL,
    .user_handler = scc_log_handler,
};
#endif

#endif
