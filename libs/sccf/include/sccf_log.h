#ifndef __SCCF_LOG_H__
#define __SCCF_LOG_H__

typedef struct logger logger_t;
extern logger_t __scc_sccf_log;
extern logger_t __scc_sccf_user;

#define SCC_LOG_HANDLER &__scc_sccf_user
#define LOG_DEFAULT_HANDLER &__scc_sccf_log
#include <scc_log.h>

#ifdef __SCCF_LOG_IMPL__
logger_t __scc_sccf_log = {
    .name = "sccf",
    .level = LOG_LEVEL_ALL,
    .handler = log_default_handler,
};

logger_t __scc_sccf_user = {
    .name = "sccf",
    .level = LOG_LEVEL_ALL,
    .user_handler = scc_log_handler,
};
#endif

#endif
