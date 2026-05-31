#include <scc_ast2ir.h>

// 判断是否为整数类型（不包括指针、浮点）
static cbool is_integer_type(const scc_hir_type_t *type) {
    switch (type->tag) {
    case SCC_HIR_TYPE_i8:
    case SCC_HIR_TYPE_i16:
    case SCC_HIR_TYPE_i32:
    case SCC_HIR_TYPE_i64:
    case SCC_HIR_TYPE_i128:
    case SCC_HIR_TYPE_u8:
    case SCC_HIR_TYPE_u16:
    case SCC_HIR_TYPE_u32:
    case SCC_HIR_TYPE_u64:
    case SCC_HIR_TYPE_u128:
        return true;
    default:
        return false;
    }
}

// 判断是否为浮点类型
static cbool is_floating_type(const scc_hir_type_t *type) {
    switch (type->tag) {
    case SCC_HIR_TYPE_f16:
    case SCC_HIR_TYPE_f32:
    case SCC_HIR_TYPE_f64:
    case SCC_HIR_TYPE_f128:
        return true;
    default:
        return false;
    }
}

// 获取整数等级（rank），参考 C11 6.3.1.1
static int integer_tag_rank(scc_hir_type_tag_t tag) {
    switch (tag) {
    case SCC_HIR_TYPE_i8:
    case SCC_HIR_TYPE_u8:
        return 1;
    case SCC_HIR_TYPE_i16:
    case SCC_HIR_TYPE_u16:
        return 2;
    case SCC_HIR_TYPE_i32:
    case SCC_HIR_TYPE_u32:
        return 3;
    case SCC_HIR_TYPE_i64:
    case SCC_HIR_TYPE_u64:
        return 4;
    case SCC_HIR_TYPE_i128:
    case SCC_HIR_TYPE_u128:
        return 5;
    default:
        return 0;
    }
}

// 获取浮点等级（等级越高精度越高）
static int floating_rank(const scc_hir_type_t *type) {
    switch (type->tag) {
    case SCC_HIR_TYPE_f16:
        return 1;
    case SCC_HIR_TYPE_f32:
        return 2;
    case SCC_HIR_TYPE_f64:
        return 3;
    case SCC_HIR_TYPE_f128:
        return 4;
    default:
        return 0;
    }
}

// 获取类型是否为有符号
static cbool is_signed_tag(scc_hir_type_tag_t tag) {
    switch (tag) {
    case SCC_HIR_TYPE_i8:
    case SCC_HIR_TYPE_i16:
    case SCC_HIR_TYPE_i32:
    case SCC_HIR_TYPE_i64:
    case SCC_HIR_TYPE_i128:
        return true;
    default:
        return false;
    }
}

// 获取无符号版本的 tag
static scc_hir_type_tag_t unsigned_tag(scc_hir_type_tag_t tag) {
    switch (tag) {
    case SCC_HIR_TYPE_i8:
    case SCC_HIR_TYPE_u8:
        return SCC_HIR_TYPE_u8;
    case SCC_HIR_TYPE_i16:
    case SCC_HIR_TYPE_u16:
        return SCC_HIR_TYPE_u16;
    case SCC_HIR_TYPE_i32:
    case SCC_HIR_TYPE_u32:
        return SCC_HIR_TYPE_u32;
    case SCC_HIR_TYPE_i64:
    case SCC_HIR_TYPE_u64:
        return SCC_HIR_TYPE_u64;
    case SCC_HIR_TYPE_i128:
    case SCC_HIR_TYPE_u128:
        return SCC_HIR_TYPE_u128;
    default:
        return tag;
    }
}

// 获取有符号版本的 tag
static scc_hir_type_tag_t signed_tag(scc_hir_type_tag_t tag) {
    switch (tag) {
    case SCC_HIR_TYPE_i8:
    case SCC_HIR_TYPE_u8:
        return SCC_HIR_TYPE_i8;
    case SCC_HIR_TYPE_i16:
    case SCC_HIR_TYPE_u16:
        return SCC_HIR_TYPE_i16;
    case SCC_HIR_TYPE_i32:
    case SCC_HIR_TYPE_u32:
        return SCC_HIR_TYPE_i32;
    case SCC_HIR_TYPE_i64:
    case SCC_HIR_TYPE_u64:
        return SCC_HIR_TYPE_i64;
    case SCC_HIR_TYPE_i128:
    case SCC_HIR_TYPE_u128:
        return SCC_HIR_TYPE_i128;
    default:
        return tag;
    }
}

// 通过 tag 快速创建类型引用
static scc_hir_type_ref_t make_type(scc_ast2ir_ctx_t *ctx,
                                    scc_hir_type_tag_t tag) {
    scc_hir_type_t desc;
    scc_hir_type_init(&desc, tag);
    return scc_hir_builder_type(&ctx->builder, &desc);
}

/**
 * @brief 整数提升（C11 6.3.1.1）
 *
 * 如果 int 可以表示原始类型的所有值，则提升为 int；
 * 否则提升为 unsigned int。
 *
 * 对于秩 >= int 的类型，不做提升。
 */
scc_hir_type_ref_t scc_ast2ir_integer_promotion(scc_ast2ir_ctx_t *ctx,
                                                scc_hir_type_ref_t type_ref) {
    scc_hir_module_t *module = scc_ast2ir_mir_module(ctx);
    scc_hir_type_t *type = scc_hir_module_get_type(module, type_ref);
    if (type == nullptr || !is_integer_type(type))
        return 0;

    int rank = integer_tag_rank(type->tag);

    // 秩 >= int（rank >= 3），无需提升
    if (rank >= 3)
        return 0;

    return make_type(ctx, SCC_HIR_TYPE_i32);
}

/**
 * @brief 寻常算术转换（C11 6.3.1.8）
 *
 * 确定二元算术操作中两个操作数的公共类型。
 *
 * 规则：
 * 1. 如果任一操作数是 long double，另一操作数转换为 long double
 * 2. 如果任一操作数是 double，另一操作数转换为 double
 * 3. 如果任一操作数是 float，另一操作数转换为 float
 * 4. 否则，对两个操作数应用整数提升，然后：
 *    a. 如果两个类型相同，无需转换
 *    b. 如果两个都是有符号或无符号，较小秩的转换为较大秩的
 *    c. 如果无符号类型的秩 >= 有符号类型的秩，有符号转换为无符号
 *    d. 如果有符号类型可以表示无符号类型的所有值，无符号转换为有符号
 *    e. 否则，两个都转换为有符号类型的无符号版本
 */
scc_hir_type_ref_t
scc_ast2ir_usual_arithmetic_conversion(scc_ast2ir_ctx_t *ctx,
                                       scc_hir_type_ref_t t1_ref,
                                       scc_hir_type_ref_t t2_ref) {
    scc_hir_module_t *module = scc_ast2ir_mir_module(ctx);
    scc_hir_type_t *t1 = scc_hir_module_get_type(module, t1_ref);
    scc_hir_type_t *t2 = scc_hir_module_get_type(module, t2_ref);

    // --- 浮点类型处理 ---
    if (is_floating_type(t1) || is_floating_type(t2)) {
        int r1 = is_floating_type(t1) ? floating_rank(t1) : 0;
        int r2 = is_floating_type(t2) ? floating_rank(t2) : 0;
        scc_hir_type_tag_t wider = (r1 >= r2) ? t1->tag : t2->tag;
        return make_type(ctx, wider);
    }

    // --- 整数类型处理 ---
    // 应用整数提升：得到提升后的 tag
    scc_hir_type_ref_t p1_ref = scc_ast2ir_integer_promotion(ctx, t1_ref);
    scc_hir_type_ref_t p2_ref = scc_ast2ir_integer_promotion(ctx, t2_ref);

    scc_hir_type_tag_t tag1 =
        (p1_ref != 0) ? scc_hir_module_get_type(module, p1_ref)->tag : t1->tag;
    scc_hir_type_tag_t tag2 =
        (p2_ref != 0) ? scc_hir_module_get_type(module, p2_ref)->tag : t2->tag;

    // 如果提升后相同，直接返回
    if (tag1 == tag2)
        return make_type(ctx, tag1);

    cbool s1 = is_signed_tag(tag1);
    cbool s2 = is_signed_tag(tag2);
    int r1 = integer_tag_rank(tag1);
    int r2 = integer_tag_rank(tag2);

    // 两个都是有符号，或两个都是无符号：较小秩转换为较大秩
    if (s1 == s2) {
        return make_type(ctx, (r1 >= r2) ? tag1 : tag2);
    }

    // 一个有符号一个无符号
    scc_hir_type_tag_t unsigned_t =
        s1 ? unsigned_tag(tag1) : unsigned_tag(tag2);
    scc_hir_type_tag_t signed_t = s1 ? tag1 : tag2;
    scc_hir_type_tag_t unsigned_other = s1 ? tag2 : tag1; // 无符号的那个
    int unsigned_rank = integer_tag_rank(unsigned_other);

    // 如果无符号类型的秩 >= 有符号类型的秩：有符号转换为无符号
    if (unsigned_rank >= integer_tag_rank(signed_t)) {
        return make_type(ctx, unsigned_t);
    }

    // 如果有符号类型可以表示无符号类型的所有值：无符号转换为有符号
    if (integer_tag_rank(signed_t) > integer_tag_rank(unsigned_other)) {
        return make_type(ctx, signed_t);
    }

    return make_type(ctx, unsigned_tag(signed_t));
}

/**
 * @brief 确定类型转换的种类
 *
 * 根据源类型和目标类型选择合适的转换方式：
 * - SEXT: 源有符号且目标更大
 * - ZEXT: 源无符号且目标更大
 * - TRUNC: 目标更小
 * - 返回 -1 表示无需转换（同类型同大小）
 */
static int determine_conv_kind(scc_hir_type_tag_t src, scc_hir_type_tag_t dst) {
    Assert(SCC_HIR_TYPE_VALID(src) && SCC_HIR_TYPE_VALID(dst));
    if (src == dst)
        return -1;

    static const int size_map[] = {
        [SCC_HIR_TYPE_i8] = 1,    [SCC_HIR_TYPE_u8] = 1,
        [SCC_HIR_TYPE_i16] = 2,   [SCC_HIR_TYPE_u16] = 2,
        [SCC_HIR_TYPE_i32] = 4,   [SCC_HIR_TYPE_u32] = 4,
        [SCC_HIR_TYPE_i64] = 8,   [SCC_HIR_TYPE_u64] = 8,
        [SCC_HIR_TYPE_i128] = 16, [SCC_HIR_TYPE_u128] = 16,
        [SCC_HIR_TYPE_f32] = 4,   [SCC_HIR_TYPE_f64] = 8,
    };

    cbool src_float = (src == SCC_HIR_TYPE_f32 || src == SCC_HIR_TYPE_f64);
    cbool dst_float = (dst == SCC_HIR_TYPE_f32 || dst == SCC_HIR_TYPE_f64);

    if (src_float && dst_float) {
        if (size_map[src] < size_map[dst])
            return SCC_HIR_CONV_SEXT;
        else
            return SCC_HIR_CONV_TRUNC;
    }

    if (src_float && !dst_float)
        return SCC_HIR_CONV_SEXT;

    if (!src_float && dst_float)
        return SCC_HIR_CONV_SEXT;

    int src_size = size_map[src];
    int dst_size = size_map[dst];

    if (dst_size > src_size) {
        return is_signed_tag(src) ? SCC_HIR_CONV_SEXT : SCC_HIR_CONV_ZEXT;
    } else if (dst_size < src_size) {
        return SCC_HIR_CONV_TRUNC;
    } else {
        return -1;
    }
}

/**
 * @brief 插入类型转换指令
 *
 * 在 IR 中插入一个 conv 节点将 value 转换为 target_type。
 * 自动选择 SEXT/ZEXT/TRUNC 或直接返回（无需转换时）。
 */
scc_hir_value_ref_t scc_ast2ir_emit_conversion(scc_ast2ir_ctx_t *ctx,
                                               scc_hir_value_ref_t value,
                                               scc_hir_type_ref_t target_type) {
    scc_hir_module_t *module = scc_ast2ir_mir_module(ctx);
    scc_hir_type_t *src_type = scc_hir_module_get_type_by_value(module, value);
    scc_hir_type_t *dst_type = scc_hir_module_get_type(module, target_type);

    if (src_type == nullptr || dst_type == nullptr)
        return value;

    if (src_type->tag == dst_type->tag)
        return value;

    int kind = determine_conv_kind(src_type->tag, dst_type->tag);
    if (kind < 0)
        return value;

    return scc_hir_builder_conv(&ctx->builder, value, target_type, kind);
}
