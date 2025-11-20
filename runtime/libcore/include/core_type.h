#ifndef __SMCC_CORE_TYPE_H__
#define __SMCC_CORE_TYPE_H__

#ifndef __SMCC_BUILTIN_TYPE__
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
#define __smcc_i8
#define __smcc_i16
#define __smcc_i32
#define __smcc_i64
#define __smcc_u8
#define __smcc_u16
#define __smcc_u32
#define __smcc_u64
#define __smcc_f32
#define __smcc_f64
#define __smcc_bool
#define __smcc_char
#define __smcc_void
#define __smcc_null
#define __smcc_isize
#define __smcc_usize
#endif

typedef union core_cvalue {
    long double ld;
    double d;
    float f;
    unsigned long long ull;

    char ch;
    /* number value */
    uint64_t n;

    /* string value */
    struct {
        char *data;
        uintptr_t len;
    } cstr;

    /* 16 byte == 128 bit */
    char val[16];
} core_cvalue_t;

#endif
