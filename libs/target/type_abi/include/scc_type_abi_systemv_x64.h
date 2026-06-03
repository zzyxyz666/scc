#ifndef __SCC_TYPE_ABI_SYSTEMV_X64_H__
#define __SCC_TYPE_ABI_SYSTEMV_X64_H__

#include "scc_type_abi.h"

/// SystemV x86-64: long = 8, long_double = 16, 全部自然对齐
static const scc_type_abi_t SCC_TYPE_ABI_SYSTEMV_X64 = {
    .ptr_size = 8,
    .ptr_align = 8,
    .endian = 0,

    .char_size = 1,
    .short_size = 2,
    .int_size = 4,
    .long_size = 8, // SysV: long = 8 bytes
    .long_long_size = 8,
    .float_size = 4,
    .double_size = 8,
    .long_double_size = 16, // SysV x86-64: long double = 80-bit extended
                            // precision, padded to 16
    .va_list_size = 8,

    .type_align = nullptr,
    .field_align = nullptr,
    .aggregate_align = nullptr,
};

#endif /* __SCC_TYPE_ABI_SYSTEMV_X64_H__ */
