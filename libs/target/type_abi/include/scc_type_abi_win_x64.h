#ifndef __SCC_TYPE_ABI_WIN_X64_H__
#define __SCC_TYPE_ABI_WIN_X64_H__

#include "scc_type_abi.h"

/// Win64: ≥16B 类型在 struct 中对齐到 8 而非 16
int scc_win64_field_align(int field_size, int natural_align);
#ifdef __SCC_TYPE_ABI_WIN_X64_IMPL__
int scc_win64_field_align(int field_size, int natural_align) {
    (void)field_size;
    return natural_align >= 16 ? 8 : natural_align;
}
#endif

static const scc_type_abi_t SCC_TYPE_ABI_WIN_X64 = {
    .ptr_size = 8,
    .ptr_align = 8,
    .endian = 0,

    .char_size = 1,
    .short_size = 2,
    .int_size = 4,
    .long_size = 4, // Win64: long = 4 bytes
    .long_long_size = 8,
    .float_size = 4,
    .double_size = 8,
    .long_double_size = 8,
    .va_list_size = 4,

    .type_align = nullptr,
    .field_align = scc_win64_field_align,
    .aggregate_align = nullptr,
};

#endif /* __SCC_TYPE_ABI_WIN_X64_H__ */
