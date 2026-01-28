#ifndef __SCC_CORE_TYPE_H__
#define __SCC_CORE_TYPE_H__

#ifndef __SCC_BUILTIN_TYPE__
#include <assert.h>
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
/// void / null
#define null        NULL

/* clang-format on */
static_assert(sizeof(cbool) == 1, "cbool size must 1");

#else
#define __scc_i8
#define __scc_i16
#define __scc_i32
#define __scc_i64
#define __scc_u8
#define __scc_u16
#define __scc_u32
#define __scc_u64
#define __scc_f32
#define __scc_f64
#define __scc_bool
#define __scc_char
#define __scc_void
#define __scc_null
#define __scc_isize
#define __scc_usize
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
