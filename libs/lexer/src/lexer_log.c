#include <lexer_log.h>

logger_t __smcc_lexer_log = {
    .name = "lexer",
    .level = LOG_LEVEL_ALL,
    .handler = log_default_handler,
};
