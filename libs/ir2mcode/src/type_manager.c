#include <type_manager.h>

int scc_ir2mcode_type_width(scc_ir_module_t *ctx, scc_ir_type_t *type) {
    /* clang-format off */
    if (ctx == nullptr || type == nullptr) {
        Panic("Invalid argument");
        return 0;
    }
    switch (type->tag) {
        case SCC_IR_TYPE_i8: case SCC_IR_TYPE_u8: return 1;
        case SCC_IR_TYPE_i16: case SCC_IR_TYPE_u16: return 2;
        case SCC_IR_TYPE_i32: case SCC_IR_TYPE_u32: return 4;
        case SCC_IR_TYPE_i64: case SCC_IR_TYPE_u64: return 8;
        case SCC_IR_TYPE_PTR: return 8;
        case SCC_IR_TYPE_ARRAY:
            return scc_ir2mcode_type_width(
                ctx,
                scc_ir_module_get_type(ctx, type->data.array.base)
            ) * type->data.array.len;
        default: return 8; // 默认64位
    }
    /* clang-format on */
}
