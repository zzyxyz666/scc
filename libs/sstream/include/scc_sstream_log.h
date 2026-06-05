#ifndef __SCC_SSTREAM_LOG_H__
#define __SCC_SSTREAM_LOG_H__

typedef struct logger logger_t;
extern logger_t __scc_sstream_log;
extern logger_t __scc_sstream_user;

#define SCC_LOG_HANDLER &__scc_sstream_user
#define LOG_DEFAULT_HANDLER &__scc_sstream_log
#include <scc_log.h>

#ifdef __SCC_SSTREAM_LOG_IMPL__
logger_t __scc_sstream_log = {
    .name = "sstream",
    .level = LOG_LEVEL_ALL,
    .handler = log_default_handler,
};

logger_t __scc_sstream_user = {
    .name = "sstream",
    .level = LOG_LEVEL_ALL,
    .user_handler = scc_log_handler,
};
#endif

#endif /* __SCC_SSTREAM_LOG_H__ */
