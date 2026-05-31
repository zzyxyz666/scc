#include <scc_ast2ir.h>
#include <scc_ast_def.h>
#include <scc_ast_utils.h>

/* ---------- internal helpers ---------- */

static cbool is_builtin_signed(scc_ast_builtin_type_t t) {
    switch (t) {
    case SCC_AST_BUILTIN_TYPE_BOOL:
    case SCC_AST_BUILTIN_TYPE_CHAR: /* implementation-defined, treat as signed */
    case SCC_AST_BUILTIN_TYPE_SHORT:
    case SCC_AST_BUILTIN_TYPE_INT:
    case SCC_AST_BUILTIN_TYPE_LONG:
    case SCC_AST_BUILTIN_TYPE_LONG_LONG:
    case SCC_AST_BUILTIN_TYPE_SIGNED_CHAR:
    case SCC_AST_BUILTIN_TYPE_SIGNED_SHORT:
    case SCC_AST_BUILTIN_TYPE_SIGNED_INT:
    case SCC_AST_BUILTIN_TYPE_SIGNED_LONG:
    case SCC_AST_BUILTIN_TYPE_SIGNED_LONG_LONG:
        return true;
    default:
        return false;
    }
}

static cbool is_builtin_unsigned(scc_ast_builtin_type_t t) {
    switch (t) {
    case SCC_AST_BUILTIN_TYPE_UNSIGNED_CHAR:
    case SCC_AST_BUILTIN_TYPE_UNSIGNED_SHORT:
    case SCC_AST_BUILTIN_TYPE_UNSIGNED_INT:
    case SCC_AST_BUILTIN_TYPE_UNSIGNED_LONG:
    case SCC_AST_BUILTIN_TYPE_UNSIGNED_LONG_LONG:
        return true;
    default:
        return false;
    }
}

/* Check whether an AST qual-type is an integer type (not pointer/float/struct) */
static cbool is_ast_integer_type(const scc_ast_qual_type_t *type) {
    if (type->base.type != SCC_AST_TYPE_BUILTIN)
        return false;
    scc_ast_builtin_type_t bt = scc_ast_canon_type(type)->builtin.type;
    return bt >= SCC_AST_BUILTIN_TYPE_BOOL &&
           bt <= SCC_AST_BUILTIN_TYPE_UNSIGNED_LONG_LONG;
}

/*
 * Truncate / sign-extend an AP value to match a target integer type width.
 * Uses the ABI calculator to determine the type's size in bytes.
 */
static cbool apply_integer_truncation(scc_ast2ir_ctx_t *ctx, scc_ap_t *val,
                                       const scc_ast_qual_type_t *target_type) {
    if (!is_ast_integer_type(target_type))
        return false;

    scc_abi_type_layout_t layout;
    ctx->abi->compute_type_layout(ctx->abi, (void *)target_type, &layout);
    int bits = layout.size * 8;
    if (bits >= (int)sizeof(scc_ap_digit) * 8)
        return true; /* no truncation needed */

    /* Extract magnitude */
    uint64_t mag = val->data.digit;
    uint64_t mask = ((uint64_t)1 << bits) - 1;
    uint64_t truncated = mag & mask;

    /* For signed types, sign-extend if the MSB is set */
    scc_ast_builtin_type_t bt = scc_ast_canon_type(target_type)->builtin.type;
    if (is_builtin_signed(bt) && (truncated >> (bits - 1)))
        truncated |= ~mask; /* set all bits above bits-1 */

    val->data.digit = truncated;
    val->len = (val->len < 0 && truncated == 0) ? 1 : val->len;
    return true;
}

/* ---------- unary expression ---------- */

static cbool eval_unary(scc_ast2ir_ctx_t *ctx, scc_ap_t *result,
                         const scc_ast_expr_t *expr) {
    scc_ap_t val;
    scc_ap_init(&val);

    if (!scc_ast2ir_eval_constant_int(ctx, &val, expr->unary.operand))
        return false;

    switch (expr->unary.op) {
    case SCC_AST_OP_UNARY_PLUS:
        result->capacity = -1;
        result->len = val.len;
        result->data.digit = val.data.digit;
        return true;
    case SCC_AST_OP_UNARY_MINUS:
        scc_ap_neg(result, &val);
        return true;
    case SCC_AST_OP_BITWISE_NOT:
        scc_ap_not(result, &val);
        return true;
    case SCC_AST_OP_LOGICAL_NOT:
        scc_ap_set_int(result, scc_ap_is_zero(&val));
        return true;
    default:
        return false;
    }
}

/* ---------- binary expression ---------- */

static cbool eval_binary(scc_ast2ir_ctx_t *ctx, scc_ap_t *result,
                          const scc_ast_expr_t *expr) {
    scc_ap_t lhs_val, rhs_val;
    scc_ap_init(&lhs_val);
    scc_ap_init(&rhs_val);

    if (!scc_ast2ir_eval_constant_int(ctx, &lhs_val, expr->binary.lhs))
        return false;
    if (!scc_ast2ir_eval_constant_int(ctx, &rhs_val, expr->binary.rhs))
        return false;

    switch (expr->binary.op) {
    /* arithmetic */
    case SCC_AST_OP_ADD:
        scc_ap_add(result, &lhs_val, &rhs_val);
        return true;
    case SCC_AST_OP_SUB:
        scc_ap_sub(result, &lhs_val, &rhs_val);
        return true;
    case SCC_AST_OP_MUL:
        scc_ap_mul(result, &lhs_val, &rhs_val);
        return true;
    case SCC_AST_OP_DIV:
        scc_ap_div(result, &lhs_val, &rhs_val);
        return true;
    case SCC_AST_OP_MOD:
        scc_ap_mod(result, &lhs_val, &rhs_val);
        return true;
    /* bitwise */
    case SCC_AST_OP_BITWISE_AND:
        scc_ap_and(result, &lhs_val, &rhs_val);
        return true;
    case SCC_AST_OP_BITWISE_OR:
        scc_ap_or(result, &lhs_val, &rhs_val);
        return true;
    case SCC_AST_OP_BITWISE_XOR:
        scc_ap_xor(result, &lhs_val, &rhs_val);
        return true;
    /* shift */
    case SCC_AST_OP_LEFT_SHIFT:
        scc_ap_shl(result, &lhs_val, (unsigned)rhs_val.data.digit);
        return true;
    case SCC_AST_OP_RIGHT_SHIFT:
        scc_ap_shr(result, &lhs_val, (unsigned)rhs_val.data.digit);
        return true;
    /* relational */
    case SCC_AST_OP_EQUAL:
        scc_ap_set_int(result, scc_ap_cmp(&lhs_val, &rhs_val) == 0);
        return true;
    case SCC_AST_OP_NOT_EQUAL:
        scc_ap_set_int(result, scc_ap_cmp(&lhs_val, &rhs_val) != 0);
        return true;
    case SCC_AST_OP_LESS:
        scc_ap_set_int(result, scc_ap_cmp(&lhs_val, &rhs_val) < 0);
        return true;
    case SCC_AST_OP_GREATER:
        scc_ap_set_int(result, scc_ap_cmp(&lhs_val, &rhs_val) > 0);
        return true;
    case SCC_AST_OP_LESS_EQUAL:
        scc_ap_set_int(result, scc_ap_cmp(&lhs_val, &rhs_val) <= 0);
        return true;
    case SCC_AST_OP_GREATER_EQUAL:
        scc_ap_set_int(result, scc_ap_cmp(&lhs_val, &rhs_val) >= 0);
        return true;
    /* logical */
    case SCC_AST_OP_LOGICAL_AND:
        if (scc_ap_is_zero(&lhs_val)) {
            scc_ap_set_int(result, 0);
        } else {
            scc_ap_set_int(result, !scc_ap_is_zero(&rhs_val));
        }
        return true;
    case SCC_AST_OP_LOGICAL_OR:
        if (!scc_ap_is_zero(&lhs_val)) {
            scc_ap_set_int(result, 1);
        } else {
            scc_ap_set_int(result, !scc_ap_is_zero(&rhs_val));
        }
        return true;
    default:
        return false;
    }
}

/* ---------- identifier (enum constant lookup) ---------- */

static cbool eval_identifier(scc_ast2ir_ctx_t *ctx, scc_ap_t *result,
                              const scc_ast_expr_t *expr) {
    if (expr->identifier._target == nullptr)
        return false;

    /* Try the ast2ir_cache — enum values are stored there as HIR integer
     * constants during scc_ast2ir_decl(SCC_AST_DECL_ENUM) */
    scc_hir_value_ref_t cached = (scc_hir_value_ref_t)(usize)scc_hashtable_get(
        &ctx->ast2ir_cache, expr->identifier._target);
    if (cached != 0) {
        scc_hir_value_t *hir_val =
            scc_hir_module_get_value(scc_ast2ir_mir_module(ctx), cached);
        if (hir_val != nullptr && hir_val->tag == SCC_HIR_VALUE_TAG_INTEGER) {
            /* shallow copy — digit mode has no heap allocation */
            result->capacity = -1;
            result->len = hir_val->data.integer.len;
            result->data.digit = hir_val->data.integer.data.digit;
            return true;
        }
    }

    /* If not cached yet, evaluate the var init recursively.
     * This handles enum-internal forward references within a single enum decl:
     *   enum { A = 1, B = A + 1 };  — when evaluating B, A may not be cached
     *   yet, but we can look at A's init expression. */
    if (expr->identifier._target->base.type == SCC_AST_DECL_VAR &&
        expr->identifier._target->var.init != nullptr) {
        return scc_ast2ir_eval_constant_int(ctx, result,
                                  expr->identifier._target->var.init);
    }

    return false;
}

/* ---------- character literal evaluation ---------- */

static int eval_char_literal(const scc_ast_expr_t *expr) {
    const char *lexme = expr->literal.lexme;
    Assert(lexme[0] == '\'');

    if (lexme[1] != '\\')
        return (unsigned char)lexme[1];

    switch (lexme[2]) {
    case 'a':
        return '\a';
    case 'b':
        return '\b';
    case 'f':
        return '\f';
    case 'n':
        return '\n';
    case 'r':
        return '\r';
    case 't':
        return '\t';
    case 'v':
        return '\v';
    case '\\':
        return '\\';
    case '\'':
        return '\'';
    case '"':
        return '"';
    case '0':
        return '\0';
    case 'x':
        /* hex escape: \xNN — parse up to 2 hex digits */
        {
            int val = 0;
            int j = 3;
            while (1) {
                char c = lexme[j];
                unsigned d;
                if (c >= '0' && c <= '9')
                    d = c - '0';
                else if (c >= 'a' && c <= 'f')
                    d = c - 'a' + 10;
                else if (c >= 'A' && c <= 'F')
                    d = c - 'A' + 10;
                else
                    break;
                val = val * 16 + d;
                j++;
            }
            return val;
        }
    default:
        /* octal: \nnn */
        if (lexme[2] >= '0' && lexme[2] <= '7') {
            int val = 0;
            int j = 2;
            while (j < 5 && lexme[j] >= '0' && lexme[j] <= '7') {
                val = val * 8 + (lexme[j] - '0');
                j++;
            }
            return val;
        }
        return (unsigned char)lexme[2];
    }
}

/* ===================================================================
 * Public API
 * =================================================================== */

cbool scc_ast2ir_eval_constant_int(scc_ast2ir_ctx_t *ctx, scc_ap_t *result,
                                    const scc_ast_expr_t *expr) {
    if (ctx == nullptr || result == nullptr || expr == nullptr)
        return false;

    scc_ap_init(result);

    switch (expr->base.type) {
    case SCC_AST_EXPR_INT_LITERAL:
        scc_ap_from_cstr(result, expr->literal.lexme, 0);
        return true;

    case SCC_AST_EXPR_CHAR_LITERAL:
        scc_ap_set_int(result, eval_char_literal(expr));
        return true;

    case SCC_AST_EXPR_BINARY:
        return eval_binary(ctx, result, expr);

    case SCC_AST_EXPR_UNARY:
        return eval_unary(ctx, result, expr);

    case SCC_AST_EXPR_COND: {
        scc_ap_t cond_val;
        scc_ap_init(&cond_val);
        if (!scc_ast2ir_eval_constant_int(ctx, &cond_val, expr->cond.cond))
            return false;
        return scc_ast2ir_eval_constant_int(ctx, result,
                                  scc_ap_is_zero(&cond_val)
                                      ? expr->cond.else_expr
                                      : expr->cond.then_expr);
    }

    case SCC_AST_EXPR_CAST: {
        if (!scc_ast2ir_eval_constant_int(ctx, result, expr->cast.expr))
            return false;
        /* Truncate / sign-extend to the target type width */
        if (!apply_integer_truncation(ctx, result, expr->cast.type))
            return false;
        return true;
    }

    case SCC_AST_EXPR_SIZE_OF: {
        scc_abi_type_layout_t layout;
        if (expr->attr_of.type) {
            ctx->abi->compute_type_layout(ctx->abi, (void *)expr->attr_of.type,
                                           &layout);
        } else if (expr->attr_of.expr) {
            /* sizeof expression: try to get the type through the ABI */
            /* For constant expressions, sema should have annotated the type */
            /* TODO: handle sizeof(expr) where expr is not a type */
            return false;
        } else {
            return false;
        }
        scc_ap_set_int(result, layout.size);
        return true;
    }

    case SCC_AST_EXPR_ALIGN_OF: {
        scc_abi_type_layout_t layout;
        if (expr->attr_of.type) {
            ctx->abi->compute_type_layout(ctx->abi, (void *)expr->attr_of.type,
                                           &layout);
        } else if (expr->attr_of.expr) {
            return false;
        } else {
            return false;
        }
        scc_ap_set_int(result, layout.alignment);
        return true;
    }

    case SCC_AST_EXPR_IDENTIFIER:
        return eval_identifier(ctx, result, expr);

    default:
        return false;
    }
}
