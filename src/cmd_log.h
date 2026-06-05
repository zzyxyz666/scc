#ifndef __SCC_CMD_LOG_H__
#define __SCC_CMD_LOG_H__
typedef struct logger logger_t;
extern logger_t __scc_cmd_log;
extern logger_t __scc_cmd_user;

#define SCC_LOG_HANDLER &__scc_cmd_user
#define LOG_DEFAULT_HANDLER &__scc_cmd_log
#include <scc_log.h>

#ifdef __SCC_CMD_LOG_IMPL__
logger_t __scc_cmd_log = {
    .name = "scc",
    .level = LOG_LEVEL_ALL,
    .handler = log_default_handler,
};

logger_t __scc_cmd_user = {
    .name = "scc",
    .level = LOG_LEVEL_ALL,
    .user_handler = scc_log_handler,
};
#endif

#endif
