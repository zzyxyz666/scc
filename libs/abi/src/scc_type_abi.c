#include <scc_ast.h>
#include <scc_hir.h>
#include <scc_type_abi.h>

void scc_abi_compute_ast_type_layout(const scc_abi_type_calc_t *ctx, void *type,
                                     scc_abi_type_layout_t *layout) {
    scc_ast_qual_type_t *ast_type = type;
    scc_abi_base_type_kind_t kind = SCC_ABI_TYPE_VOID;
    switch (scc_ast_canon_type(ast_type)->builtin.type) {
    case SCC_AST_BUILTIN_TYPE_VA_LIST:
        kind = SCC_ABI_TYPE_VA_LIST;
        break;
    case SCC_AST_BUILTIN_TYPE_BOOL:
        kind = SCC_ABI_TYPE_I_INT;
        break;
    case SCC_AST_BUILTIN_TYPE_VOID:
        kind = SCC_ABI_TYPE_VOID;
        break;
    case SCC_AST_BUILTIN_TYPE_CHAR:
        kind = SCC_ABI_TYPE_CHAR;
        break;
    case SCC_AST_BUILTIN_TYPE_UNSIGNED_CHAR:
        kind = SCC_ABI_TYPE_U_CHAR;
        break;
    case SCC_AST_BUILTIN_TYPE_SIGNED_CHAR:
        kind = SCC_ABI_TYPE_I_CHAR;
        break;
    case SCC_AST_BUILTIN_TYPE_SHORT:
        kind = SCC_ABI_TYPE_I_SHORT;
        break;
    case SCC_AST_BUILTIN_TYPE_SIGNED_SHORT:
        kind = SCC_ABI_TYPE_I_SHORT;
        break;
    case SCC_AST_BUILTIN_TYPE_UNSIGNED_SHORT:
        kind = SCC_ABI_TYPE_U_SHORT;
        break;
    case SCC_AST_BUILTIN_TYPE_INT:
        kind = SCC_ABI_TYPE_I_INT;
        break;
    case SCC_AST_BUILTIN_TYPE_SIGNED_INT:
        kind = SCC_ABI_TYPE_I_INT;
        break;
    case SCC_AST_BUILTIN_TYPE_UNSIGNED_INT:
        kind = SCC_ABI_TYPE_U_INT;
        break;
    case SCC_AST_BUILTIN_TYPE_LONG:
        kind = SCC_ABI_TYPE_I_LONG;
        break;
    case SCC_AST_BUILTIN_TYPE_SIGNED_LONG:
        kind = SCC_ABI_TYPE_I_LONG;
        break;
    case SCC_AST_BUILTIN_TYPE_UNSIGNED_LONG:
        kind = SCC_ABI_TYPE_U_LONG;
        break;
    case SCC_AST_BUILTIN_TYPE_LONG_LONG:
        kind = SCC_ABI_TYPE_I_LONG_LONG;
        break;
    case SCC_AST_BUILTIN_TYPE_SIGNED_LONG_LONG:
        kind = SCC_ABI_TYPE_I_LONG_LONG;
        break;
    case SCC_AST_BUILTIN_TYPE_UNSIGNED_LONG_LONG:
        kind = SCC_ABI_TYPE_U_LONG_LONG;
        break;
    case SCC_AST_BUILTIN_TYPE_FLOAT:
        kind = SCC_ABI_TYPE_FLOAT;
        break;
    case SCC_AST_BUILTIN_TYPE_DOUBLE:
        kind = SCC_ABI_TYPE_DOUBLE;
        break;
    default:
        Panic("Unsupported AST type: %d",
              scc_ast_canon_type(ast_type)->builtin.type);
        break;
    }
    scc_abi_get_base_type_layout(ctx->impls, kind, layout);
}
