#ifndef __SCC_CORE_LOG_H__
#define __SCC_CORE_LOG_H__

#ifndef log_vsnprintf
#define log_vsnprintf scc_vsnprintf
#endif

#ifndef log_puts
#define log_puts(str) scc_printf("%s\n", str)
#endif

#ifndef log_abort
#define log_abort scc_abort
#endif
#include <log.h>

#endif /* __SCC_CORE_LOG_H__ */
