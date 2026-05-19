#ifndef __SCC_CORE_MACRO_H__
#define __SCC_CORE_MACRO_H__

#define _SCC_STR(str) #str
#define SCC_STR(str) _SCC_STR(str)

#define SCC_ARRLEN(arr) (sizeof(arr) / sizeof(arr[0]))
#define SCC_FUNC
#define SCC_CALL(self, func, ...) (((self)->func)(self, ##__VA_ARGS__))
#define SCC_TCALL(self, type, func, ...)                                       \
    ((((type)(self))->func)(self, ##__VA_ARGS__))

#define scc_min(a, b) ((a) < (b) ? (a) : (b))
#define scc_max(a, b) ((a) > (b) ? (a) : (b))

#ifdef __GNUC__
#define SCC_MAYBE_UNUSED __attribute__((unused))
#elif defined(_MSC_VER)
#define SCC_MAYBE_UNUSED __pragma(warning(suppress : 4100))
#elif defined(__clang__)
#define SCC_MAYBE_UNUSED __attribute__((unused))
#else
#define SCC_MAYBE_UNUSED
#endif

#endif // __SCC_CORE_MACRO_H__
