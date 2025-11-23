#ifndef __SMCC_CORE_H__
#define __SMCC_CORE_H__

#include <core_impl.h>
#include <core_macro.h>
#include <core_mem.h>

#define __SMCC_LOG_NO_STD_IMPL__
#ifndef log_snprintf
#define log_snprintf smcc_snprintf
#endif
#ifndef log_printf
#define log_printf smcc_eprintf
#endif
#ifndef log_exit
#define log_exit smcc_exit
#endif
#include <log.h>

#define _SMCC_STR(str) #str
#define SMCC_STR(str) _SMCC_STR(str)

#define SMCC_ARRLEN(arr) (sizeof(arr) / sizeof(arr[0]))
#include <core_pos.h>
#include <core_str.h>
#include <core_stream.h>
#include <core_vec.h>

#endif // __SMCC_CORE_H__
