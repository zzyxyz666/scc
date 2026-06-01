#include <scc_ast2ir.h>

static int ast_base_type_size(const scc_type_abi_t *abi,
                               scc_ast_builtin_type_t bt) {
    switch (bt) {
    case SCC_AST_BUILTIN_TYPE_VOID:
        return 0;
    case SCC_AST_BUILTIN_TYPE_VA_LIST:
        return abi->va_list_size;
    case SCC_AST_BUILTIN_TYPE_BOOL:
        return 1;
    case SCC_AST_BUILTIN_TYPE_CHAR:
    case SCC_AST_BUILTIN_TYPE_SIGNED_CHAR:
    case SCC_AST_BUILTIN_TYPE_UNSIGNED_CHAR:
        return abi->char_size;
    case SCC_AST_BUILTIN_TYPE_SHORT:
    case SCC_AST_BUILTIN_TYPE_SIGNED_SHORT:
    case SCC_AST_BUILTIN_TYPE_UNSIGNED_SHORT:
        return abi->short_size;
    case SCC_AST_BUILTIN_TYPE_INT:
    case SCC_AST_BUILTIN_TYPE_SIGNED_INT:
    case SCC_AST_BUILTIN_TYPE_UNSIGNED_INT:
        return abi->int_size;
    case SCC_AST_BUILTIN_TYPE_LONG:
    case SCC_AST_BUILTIN_TYPE_SIGNED_LONG:
    case SCC_AST_BUILTIN_TYPE_UNSIGNED_LONG:
        return abi->long_size;
    case SCC_AST_BUILTIN_TYPE_LONG_LONG:
    case SCC_AST_BUILTIN_TYPE_SIGNED_LONG_LONG:
    case SCC_AST_BUILTIN_TYPE_UNSIGNED_LONG_LONG:
        return abi->long_long_size;
    case SCC_AST_BUILTIN_TYPE_FLOAT:
        return abi->float_size;
    case SCC_AST_BUILTIN_TYPE_DOUBLE:
        return abi->double_size;
    case SCC_AST_BUILTIN_TYPE_LONG_DOUBLE:
        return abi->long_double_size;
    default:
        Panic("Unsupported AST builtin type: %d", bt);
        return 0;
    }
}

static cbool is_signed_builtin(scc_ast_builtin_type_t bt) {
    switch (bt) {
    case SCC_AST_BUILTIN_TYPE_BOOL:
    case SCC_AST_BUILTIN_TYPE_UNSIGNED_CHAR:
    case SCC_AST_BUILTIN_TYPE_UNSIGNED_SHORT:
    case SCC_AST_BUILTIN_TYPE_UNSIGNED_INT:
    case SCC_AST_BUILTIN_TYPE_UNSIGNED_LONG:
    case SCC_AST_BUILTIN_TYPE_UNSIGNED_LONG_LONG:
        return false;
    default:
        return true;
    }
}

scc_hir_type_ref_t
scc_ast2ir_parse_base_type(scc_ast2ir_ctx_t *ctx,
                           const scc_ast_qual_type_t *ast_type) {
    scc_ast_builtin_type_t bt = scc_ast_canon_type(ast_type)->builtin.type;
    int size = ast_base_type_size(ctx->type_abi, bt);

    if (bt == SCC_AST_BUILTIN_TYPE_VOID ||
        bt == SCC_AST_BUILTIN_TYPE_VA_LIST) {
        return scc_hir_builder_type_void(&ctx->builder);
    }

    cbool is_signed = is_signed_builtin(bt);

    // 浮点类型
    switch (bt) {
    case SCC_AST_BUILTIN_TYPE_FLOAT:
    case SCC_AST_BUILTIN_TYPE_DOUBLE:
    case SCC_AST_BUILTIN_TYPE_LONG_DOUBLE:
        switch (size) {
        case 4:
            return scc_hir_builder_type_f32(&ctx->builder);
        case 8:
            return scc_hir_builder_type_f64(&ctx->builder);
        default:
            Panic("Unsupported float size: %d", size);
        }
    default:
        break;
    }

    // 整数类型
    switch (size) {
    case 1:
        return is_signed ? scc_hir_builder_type_i8(&ctx->builder)
                         : scc_hir_builder_type_u8(&ctx->builder);
    case 2:
        return is_signed ? scc_hir_builder_type_i16(&ctx->builder)
                         : scc_hir_builder_type_u16(&ctx->builder);
    case 4:
        return is_signed ? scc_hir_builder_type_i32(&ctx->builder)
                         : scc_hir_builder_type_u32(&ctx->builder);
    case 8:
        return is_signed ? scc_hir_builder_type_i64(&ctx->builder)
                         : scc_hir_builder_type_u64(&ctx->builder);
    default:
        Panic("Unsupported integer size: %d", size);
        return SCC_HIR_REF_nullptr;
    }
}
