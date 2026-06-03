#ifndef __SCC_TYPE_ABI_H__
#define __SCC_TYPE_ABI_H__

#include <scc_core.h>

/// 类型布局的三个本质可变点
typedef struct scc_type_abi scc_type_abi_t;

struct scc_type_abi {
    int ptr_size;
    int ptr_align;
    int endian; // 0 = little, 1 = big

    // C 类型大小 (AST → HIR 时需要)
    int char_size;
    int short_size;
    int int_size;
    int long_size;
    int long_long_size;
    int float_size;
    int double_size;
    int long_double_size;
    int va_list_size;

    // byte_size → 对齐。nullptr = 自然对齐 (return byte_size)
    int (*type_align)(int byte_size);

    // 字段对齐覆盖。nullptr = 用 type_align 的值
    int (*field_align)(int field_size, int natural_align);

    // 聚合体总对齐。nullptr = max 字段 align
    int (*aggregate_align)(int max_field_align);
};

static inline int scc_type_abi_get_type_align(const scc_type_abi_t *abi,
                                              int byte_size) {
    return abi->type_align ? abi->type_align(byte_size) : byte_size;
}

static inline int scc_type_abi_get_field_align(const scc_type_abi_t *abi,
                                               int field_size,
                                               int natural_align) {
    return abi->field_align ? abi->field_align(field_size, natural_align)
                            : natural_align;
}

static inline int scc_type_abi_get_aggregate_align(const scc_type_abi_t *abi,
                                                   int max_field_align) {
    return abi->aggregate_align ? abi->aggregate_align(max_field_align)
                                : max_field_align;
}

#endif /* __SCC_TYPE_ABI_H__ */
