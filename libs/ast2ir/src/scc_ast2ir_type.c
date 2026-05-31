#include <scc_ast2ir.h>

scc_hir_type_ref_t
scc_ast2ir_parse_base_type(scc_ast2ir_ctx_t *ctx,
                           const scc_ast_qual_type_t *ast_type) {
    scc_abi_type_layout_t layout;
    // 映射内置类型
    ctx->abi->compute_type_layout(ctx->abi, (void *)ast_type, &layout);
    switch (scc_ast_canon_type(ast_type)->builtin.type) {
        // FIXME it not a void
    case SCC_AST_BUILTIN_TYPE_VA_LIST:
    case SCC_AST_BUILTIN_TYPE_VOID:
        return scc_hir_builder_type_void(&ctx->builder);
    case SCC_AST_BUILTIN_TYPE_BOOL:
    case SCC_AST_BUILTIN_TYPE_SIGNED_CHAR:
    case SCC_AST_BUILTIN_TYPE_SHORT:
    case SCC_AST_BUILTIN_TYPE_SIGNED_SHORT:
    case SCC_AST_BUILTIN_TYPE_INT:
    case SCC_AST_BUILTIN_TYPE_SIGNED_INT:
    case SCC_AST_BUILTIN_TYPE_LONG:
    case SCC_AST_BUILTIN_TYPE_SIGNED_LONG:
    case SCC_AST_BUILTIN_TYPE_LONG_LONG:
    case SCC_AST_BUILTIN_TYPE_SIGNED_LONG_LONG:
        switch (layout.size) {
        case 1:
            return scc_hir_builder_type_i8(&ctx->builder);
        case 2:
            return scc_hir_builder_type_i16(&ctx->builder);
        case 4:
            return scc_hir_builder_type_i32(&ctx->builder);
        case 8:
            return scc_hir_builder_type_i64(&ctx->builder);
            break;
        default:
            break;
        }
        break;
    case SCC_AST_BUILTIN_TYPE_CHAR:
        // TODO CHAR TO BE UNSIGNED CHAR
    case SCC_AST_BUILTIN_TYPE_UNSIGNED_CHAR:
    case SCC_AST_BUILTIN_TYPE_UNSIGNED_SHORT:
    case SCC_AST_BUILTIN_TYPE_UNSIGNED_INT:
    case SCC_AST_BUILTIN_TYPE_UNSIGNED_LONG:
    case SCC_AST_BUILTIN_TYPE_UNSIGNED_LONG_LONG:
        switch (layout.size) {
        case 1:
            return scc_hir_builder_type_u8(&ctx->builder);
        case 2:
            return scc_hir_builder_type_u16(&ctx->builder);
        case 4:
            return scc_hir_builder_type_u32(&ctx->builder);
        case 8:
            return scc_hir_builder_type_u64(&ctx->builder);
            break;
        default:
            break;
        }
        break;
    case SCC_AST_BUILTIN_TYPE_FLOAT:
    case SCC_AST_BUILTIN_TYPE_DOUBLE:
        switch (layout.size) {
        case 4:
            return scc_hir_builder_type_f32(&ctx->builder);
        case 8:
            return scc_hir_builder_type_f64(&ctx->builder);
            break;
        default:
            break;
        }
    default:
        Panic("Unsupported AST type: %d",
              scc_ast_canon_type(ast_type)->builtin.type);
        break;
    }
    return SCC_HIR_REF_nullptr;
}
