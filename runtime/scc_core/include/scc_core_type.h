#ifndef __SCC_CORE_TYPE_H__
#define __SCC_CORE_TYPE_H__

#ifndef __SCC__
#include <assert.h>
#include <stdarg.h>
#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

/* clang-format off */
typedef int8_t      i8;
typedef int16_t     i16;
typedef int32_t     i32;
typedef int64_t     i64;
typedef uint8_t     u8;
typedef uint16_t    u16;
typedef uint32_t    u32;
typedef uint64_t    u64;

typedef intptr_t    isize;
typedef uintptr_t   usize;
typedef ptrdiff_t   pdiff;

typedef float       f32;
typedef double      f64;

typedef bool        cbool;
/// void / nullptr
#ifndef nullptr
#define nullptr     NULL
#endif

/* clang-format on */
/* clang-format off */
#else

#include <stdarg.h>
#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

typedef int8_t      i8;
typedef int16_t     i16;
typedef int32_t     i32;
typedef int64_t     i64;
typedef uint8_t     u8;
typedef uint16_t    u16;
typedef uint32_t    u32;
typedef uint64_t    u64;

typedef intptr_t    isize;
typedef uintptr_t   usize;
typedef ptrdiff_t   pdiff;

typedef float       f32;
typedef double      f64;

typedef bool        cbool;

#ifndef nullptr
#define nullptr        nullptr
#endif

/* clang-format on */
#endif

typedef union scc_cvalue {
    long double ld;
    double d;
    float f;
    unsigned long long ull;

    char ch;
    /* number value */
    uint64_t u;
    int64_t i;

    /* string value */
    struct {
        char *data;
        uintptr_t len;
    } cstr;

    /* 16 byte == 128 bit */
    char val[16];
} scc_cvalue_t;

#endif /* __SCC_CORE_TYPE_H__ */
