#ifndef __SCC_LEXER_LOG_H__
#define __SCC_LEXER_LOG_H__

typedef struct logger logger_t;
extern logger_t __scc_lexer_log;
extern logger_t __scc_lexer_user;

#define SCC_LOG_HANDLER &__scc_lexer_user
#define LOG_DEFAULT_HANDLER &__scc_lexer_log
#include <scc_log.h>

#ifdef __SCC_LEXER_LOG_IMPL__
logger_t __scc_lexer_log = {
    .name = "lexer",
    .level = LOG_LEVEL_ALL,
    .handler = log_default_handler,
};

logger_t __scc_lexer_user = {
    .name = "lexer",
    .level = LOG_LEVEL_ALL,
    .user_handler = scc_log_handler,
};
#endif

#endif /* __SCC_LEXER_LOG_H__ */
