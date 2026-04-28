/**
 * @file scc_abi_type.h
 * @brief 目标无关的类型布局描述接口
 * @note 本模块仅定义接口。
 */

#ifndef __SCC_ABI_TYPE_H__
#define __SCC_ABI_TYPE_H__

#include <scc_core.h>

/**
 * @brief ABI 基础类型类别枚举。
 *
 * 用于快速查询目标预定义的基本类型属性。复杂类型（指针、数组、结构体）
 * 通过组合与递归计算。
 */
typedef enum scc_abi_base_type_kind {
    SCC_ABI_TYPE_VOID,
    SCC_ABI_TYPE_VA_LIST,
    SCC_ABI_TYPE_CHAR,
    SCC_ABI_TYPE_I_CHAR,
    SCC_ABI_TYPE_U_CHAR,
    SCC_ABI_TYPE_I_SHORT,
    SCC_ABI_TYPE_U_SHORT,
    SCC_ABI_TYPE_I_INT,
    SCC_ABI_TYPE_U_INT,
    SCC_ABI_TYPE_I_LONG,
    SCC_ABI_TYPE_U_LONG,
    SCC_ABI_TYPE_I_LONG_LONG,
    SCC_ABI_TYPE_U_LONG_LONG,
    SCC_ABI_TYPE_PTR,
    SCC_ABI_TYPE_FLOAT,
    SCC_ABI_TYPE_DOUBLE,
    SCC_ABI_TYPE_USIZE,
    SCC_ABI_TYPE_ISIZE,
    /* 可扩展：I128, F16, F128, VECTOR, ... */
} scc_abi_base_type_kind_t;

/**
 * @brief 单个类型的布局信息。
 */
typedef struct scc_abi_type_layout {
    int size;      /**< 类型占用的字节数 */
    int alignment; /**< 类型的对齐要求（字节边界） */
} scc_abi_type_layout_t;

typedef struct {
    scc_abi_base_type_kind_t kind;
    scc_abi_type_layout_t layout;
} scc_abi_base_type_impl_t;
#define SCC_ABI_BASE_TYPE_IMPL(type, bytes_size, alians)                       \
    [type] = {                                                                 \
        .kind = type,                                                          \
        .layout.size = bytes_size,                                             \
        .layout.alignment = alians,                                            \
    }

/**
 * @brief 单个结构体字段的布局信息。
 * 由目标布局算法填充，用于 IR 的 getelementptr 常量索引计算。
 */
typedef struct scc_abi_field_layout {
    int offset;    /**< 字段相对于结构体基址的字节偏移 */
    int size;      /**< 字段自身大小 */
    int alignment; /**< 字段的对齐要求 */
} scc_abi_field_layout_t;

typedef SCC_VEC(scc_abi_field_layout_t) scc_abi_field_layout_vec_t;

/**
 * @brief 获取基本类型的布局信息。
 *
 * 目标必须实现此函数，为每个 scc_abi_base_type_kind_t 返回正确的
 * size/alignment。
 *
 * @param kind 基本类型类别
 * @param layout 输出参数，存放布局信息
 * @return 成功返回 0，若 kind 不支持则返回 -1
 */
static inline void
scc_abi_get_base_type_layout(const scc_abi_base_type_impl_t *impls,
                             scc_abi_base_type_kind_t kind,
                             scc_abi_type_layout_t *layout) {
    if (impls[kind].kind != kind)
        Panic("invalid base type kind");
    *layout = impls[kind].layout;
}

typedef struct scc_abi_type_calc scc_abi_type_calc_t;

void scc_abi_compute_ast_type_layout(const scc_abi_type_calc_t *ctx, void *type,
                                     scc_abi_type_layout_t *layout);

typedef struct scc_abi_type_calc {
    void *ctx;
    const scc_abi_base_type_impl_t *impls;
    /// @brief 可以是系统内置的结构,比如 struct int128_t
    void (*compute_type_layout)(const scc_abi_type_calc_t *ctx, void *type,
                                scc_abi_type_layout_t *layout);
    /// @brief
    void (*compute_field_layout)(const scc_abi_type_calc_t *ctx, void *type,
                                 scc_abi_field_layout_vec_t *field_layouts);
} scc_abi_type_calc_t;

#endif /* __SCC_ABI_TYPE_H__ */
