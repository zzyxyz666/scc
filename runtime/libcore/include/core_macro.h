#ifndef __SCC_CORE_MACRO_H__
#define __SCC_CORE_MACRO_H__

#define _SCC_STR(str) #str
#define SCC_STR(str) _SCC_STR(str)

#define SCC_ARRLEN(arr) (sizeof(arr) / sizeof(arr[0]))

#define SCC_FUNC

#endif // __SCC_CORE_MACRO_H__
