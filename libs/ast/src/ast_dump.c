/**
 * @file ast_dump.c
 * @brief AST dump 实现
 */

#include <ast_dump.h>

#define PRINT_VALUE(ctx, fmt, value)                                           \
    SCC_TREE_DUMP_PRINT_PURE(ctx, ctx->value_color, fmt, value)

#define PRINT_NODE(ctx, name, value)                                           \
    SCC_TREE_DUMP_PRINT_PURE(ctx, ctx->node_color, "%s", name)

#define PRINT_QUOTED_VALUE(ctx, str)                                           \
    SCC_TREE_DUMP_PRINT_AROUND(ctx, ctx->value_color, "'", "%s", str)

static const char *node_type_names[] = {
    [SCC_AST_UNKNOWN] = "Unknown",
    [scc_ast_decl_t_BEGIN] = "ERROR",
    [SCC_AST_DECL_LIST] = "DeclList",
    [SCC_AST_DECL_VAR] = "VarDecl",
    [SCC_AST_DECL_FUNC] = "FuncDecl",
    [SCC_AST_DECL_PARAM] = "ParamDecl",
    [SCC_AST_DECL_STRUCT] = "StructDecl",
    [SCC_AST_DECL_UNION] = "UnionDecl",
    [SCC_AST_DECL_ENUM] = "EnumDecl",
    [SCC_AST_DECL_TYPEDEF] = "TypedefDecl",
    [scc_ast_decl_t_END] = "ERROR",
    [scc_ast_stmt_t_BEGIN] = "ERROR",
    [SCC_AST_STMT_COMPOUND] = "CompoundStmt",
    [SCC_AST_STMT_EXPR] = "ExprStmt",
    [SCC_AST_STMT_IF] = "IfStmt",
    [SCC_AST_STMT_WHILE] = "WhileStmt",
    [SCC_AST_STMT_DO_WHILE] = "DoWhileStmt",
    [SCC_AST_STMT_FOR] = "ForStmt",
    [SCC_AST_STMT_SWITCH] = "SwitchStmt",
    [SCC_AST_STMT_CASE] = "CaseStmt",
    [SCC_AST_STMT_DEFAULT] = "DefaultStmt",
    [SCC_AST_STMT_BREAK] = "BreakStmt",
    [SCC_AST_STMT_CONTINUE] = "ContinueStmt",
    [SCC_AST_STMT_RETURN] = "ReturnStmt",
    [SCC_AST_STMT_GOTO] = "GotoStmt",
    [SCC_AST_STMT_LABEL] = "LabelStmt",
    [scc_ast_stmt_t_END] = "ERROR",
    [scc_ast_expr_t_BEGIN] = "ERROR",
    [SCC_AST_EXPR_BINARY] = "BinaryExpr",
    [SCC_AST_EXPR_UNARY] = "UnaryExpr",
    [SCC_AST_EXPR_COND] = "ConditionalExpr",
    [SCC_AST_EXPR_CALL] = "CallExpr",
    [SCC_AST_EXPR_ARRAY_SUBSCRIPT] = "ArraySubscriptExpr",
    [SCC_AST_EXPR_MEMBER] = "MemberExpr",
    [SCC_AST_EXPR_PTR_MEMBER] = "PtrMemberExpr",
    [SCC_AST_EXPR_CAST] = "CastExpr",
    [SCC_AST_EXPR_SIZE_OF] = "SizeofExpr",
    [SCC_AST_EXPR_ALIGN_OF] = "AlignofExpr",
    [SCC_AST_EXPR_COMPOUND] = "CompoundExpr",
    [SCC_AST_EXPR_LVALUE] = "LvalueExpr",
    [SCC_AST_EXPR_INT_LITERAL] = "IntLiteralExpr",
    [SCC_AST_EXPR_FLOAT_LITERAL] = "FloatLiteralExpr",
    [SCC_AST_EXPR_CHAR_LITERAL] = "CharLiteralExpr",
    [SCC_AST_EXPR_STRING_LITERAL] = "StringLiteralExpr",
    [SCC_AST_EXPR_IDENTIFIER] = "IdentifierExpr",
    [scc_ast_expr_t_END] = "ERROR",
    [scc_ast_type_t_BEGIN] = "ERROR",
    [SCC_AST_TYPE_BUILTIN] = "BuiltinType",
    [SCC_AST_TYPE_POINTER] = "PointerType",
    [SCC_AST_TYPE_ARRAY] = "ArrayType",
    [SCC_AST_TYPE_FUNCTION] = "FunctionType",
    [SCC_AST_TYPE_STRUCT] = "StructType",
    [SCC_AST_TYPE_UNION] = "UnionType",
    [SCC_AST_TYPE_ENUM] = "EnumType",
    [SCC_AST_TYPE_TYPEDEF] = "TypedefType",
    [scc_ast_type_t_END] = "ERROR",
    [scc_ast_translation_unit_t_BEGIN] = "ERROR",
    [SCC_AST_TRANSLATION_UNIT] = "TranslationUnit",
    [scc_ast_translation_unit_t_END] = "ERROR",
};

static const char *get_node_type_str(scc_ast_node_type_t type) {
    return node_type_names[type];
}

static const char *builtin_type_names[] = {
    [SCC_AST_BUILTIN_TYPE_UNKNOWN] = "<unknown type>",
    [SCC_AST_BUILTIN_TYPE_VA_LIST] = "...",
    [SCC_AST_BUILTIN_TYPE_VOID] = "void",
    [SCC_AST_BUILTIN_TYPE_BOOL] = "bool",
    [SCC_AST_BUILTIN_TYPE_CHAR] = "char",
    [SCC_AST_BUILTIN_TYPE_SHORT] = "short",
    [SCC_AST_BUILTIN_TYPE_INT] = "int",
    [SCC_AST_BUILTIN_TYPE_LONG] = "long",
    [SCC_AST_BUILTIN_TYPE_LONG_LONG] = "long long",
    [SCC_AST_BUILTIN_TYPE_UNSIGNED_CHAR] = "unsigned char",
    [SCC_AST_BUILTIN_TYPE_UNSIGNED_SHORT] = "unsigned short",
    [SCC_AST_BUILTIN_TYPE_UNSIGNED_INT] = "unsigned int",
    [SCC_AST_BUILTIN_TYPE_UNSIGNED_LONG] = "unsigned long",
    [SCC_AST_BUILTIN_TYPE_UNSIGNED_LONG_LONG] = "unsigned long long",
    [SCC_AST_BUILTIN_TYPE_SIGNED_CHAR] = "signed char",
    [SCC_AST_BUILTIN_TYPE_SIGNED_SHORT] = "signed short",
    [SCC_AST_BUILTIN_TYPE_SIGNED_INT] = "signed int",
    [SCC_AST_BUILTIN_TYPE_SIGNED_LONG] = "signed long",
    [SCC_AST_BUILTIN_TYPE_SIGNED_LONG_LONG] = "signed long long",
    [SCC_AST_BUILTIN_TYPE_FLOAT] = "float",
    [SCC_AST_BUILTIN_TYPE_DOUBLE] = "double",
    [SCC_AST_BUILTIN_TYPE_LONG_DOUBLE] = "long double",
    [SCC_AST_BUILTIN_TYPE_COMPLEX_FLOAT] = "complex float",
    [SCC_AST_BUILTIN_TYPE_COMPLEX_DOUBLE] = "complex double",
    [SCC_AST_BUILTIN_TYPE_COMPLEX_LONG_DOUBLE] = "complex long double",
};

static const char *get_builtin_type_str(scc_ast_builtin_type_t type) {
    return builtin_type_names[type];
}

// 获取操作符字符串
static const char *get_op_str(scc_ast_expr_op_t op) {
    switch (op) {
    case SCC_AST_OP_ASSIGN:
        return "=";
    case SCC_AST_OP_ASSIGN_ADD:
        return "+=";
    case SCC_AST_OP_ASSIGN_SUB:
        return "-=";
    case SCC_AST_OP_ASSIGN_MUL:
        return "*=";
    case SCC_AST_OP_ASSIGN_DIV:
        return "/=";
    case SCC_AST_OP_ASSIGN_MOD:
        return "%=";
    case SCC_AST_OP_ASSIGN_AND:
        return "&=";
    case SCC_AST_OP_ASSIGN_XOR:
        return "^=";
    case SCC_AST_OP_ASSIGN_OR:
        return "|=";
    case SCC_AST_OP_ASSIGN_LSHIFT:
        return "<<=";
    case SCC_AST_OP_ASSIGN_RSHIFT:
        return ">>=";
    case SCC_AST_OP_CONDITIONAL:
        return "? :";
    case SCC_AST_OP_LOGICAL_OR:
        return "||";
    case SCC_AST_OP_LOGICAL_AND:
        return "&&";
    case SCC_AST_OP_BITWISE_OR:
        return "|";
    case SCC_AST_OP_BITWISE_XOR:
        return "^";
    case SCC_AST_OP_BITWISE_AND:
        return "&";
    case SCC_AST_OP_EQUAL:
        return "==";
    case SCC_AST_OP_NOT_EQUAL:
        return "!=";
    case SCC_AST_OP_LESS:
        return "<";
    case SCC_AST_OP_GREATER:
        return ">";
    case SCC_AST_OP_LESS_EQUAL:
        return "<=";
    case SCC_AST_OP_GREATER_EQUAL:
        return ">=";
    case SCC_AST_OP_LEFT_SHIFT:
        return "<<";
    case SCC_AST_OP_RIGHT_SHIFT:
        return ">>";
    case SCC_AST_OP_ADD:
        return "+";
    case SCC_AST_OP_SUB:
        return "-";
    case SCC_AST_OP_MUL:
        return "*";
    case SCC_AST_OP_DIV:
        return "/";
    case SCC_AST_OP_MOD:
        return "%";
    case SCC_AST_OP_UNARY_PLUS:
        return "+";
    case SCC_AST_OP_UNARY_MINUS:
        return "-";
    case SCC_AST_OP_ADDRESS_OF:
        return "&";
    case SCC_AST_OP_INDIRECTION:
        return "*";
    case SCC_AST_OP_BITWISE_NOT:
        return "~";
    case SCC_AST_OP_LOGICAL_NOT:
        return "!";
    case SCC_AST_OP_PREFIX_INCREMENT:
        return "++";
    case SCC_AST_OP_PREFIX_DECREMENT:
        return "--";
    case SCC_AST_OP_POSTFIX_INCREMENT:
        return "++";
    case SCC_AST_OP_POSTFIX_DECREMENT:
        return "--";
    case SCC_AST_OP_MEMBER_ACCESS:
        return ".";
    case SCC_AST_OP_PTR_MEMBER_ACCESS:
        return "->";
    default:
        return "<op>";
    }
}

// 通用的开始节点打印函数
static inline void start_node_dump(scc_ast_node_t *node,
                                   scc_tree_dump_ctx_t *ctx) {
    scc_tree_print_indent(ctx);
    SCC_TREE_DUMP_PRINT_PURE(ctx, ctx->node_color, "%s",
                             get_node_type_str(node->type));
}

// 通用的结束节点打印函数
static inline void end_node_dump(scc_tree_dump_ctx_t *ctx) {
    scc_tree_dump_printf(ctx, "\n");
}

// 通用的递归转储辅助函数
static inline void dump_child_node(scc_ast_node_t *child,
                                   scc_tree_dump_ctx_t *ctx, cbool is_last) {
    if (!child)
        return;

    scc_vec_push(ctx->stack, is_last);
    scc_ast_dump_node(ctx, child);
    (void)scc_vec_pop(ctx->stack);
}

// 用于构建复合类型名称的宏
#define BUILD_TYPE_NAME(ctx, prefix, name)                                     \
    do {                                                                       \
        if (ctx->use_color) {                                                  \
            scc_tree_dump_printf(ctx, "%s'%s%s%s'%s", ctx->value_color,        \
                                 prefix, name, ctx->reset_color,               \
                                 ctx->reset_color);                            \
        } else {                                                               \
            scc_tree_dump_printf(ctx, "'%s%s'", prefix, name);                 \
        }                                                                      \
    } while (0)

static inline void dump_quals(scc_ast_decl_specifier_t quals,
                              scc_tree_dump_ctx_t *ctx) {
    if (quals.is_atomic) {
        PRINT_QUOTED_VALUE(ctx, "atomic");
    }
    if (quals.is_restrict) {
        PRINT_QUOTED_VALUE(ctx, "restrict");
    }
    if (quals.is_volatile) {
        PRINT_QUOTED_VALUE(ctx, "volatile");
    }
    if (quals.is_const) {
        PRINT_QUOTED_VALUE(ctx, "const");
    }
    if (quals.is_inline) {
        PRINT_QUOTED_VALUE(ctx, "inline");
    }
    if (quals.is_extern) {
        PRINT_QUOTED_VALUE(ctx, "extern");
    }
}

// 递归转储类型
static void dump_type_impl(scc_ast_type_t *type, scc_tree_dump_ctx_t *ctx) {
    if (!type)
        return;

    start_node_dump(&type->base, ctx);

    dump_quals(type->quals, ctx);

    // 根据类型输出特定信息
    switch (type->base.type) {
    case SCC_AST_TYPE_BUILTIN:
        PRINT_QUOTED_VALUE(ctx, get_builtin_type_str(type->builtin.type));
        break;
    case SCC_AST_TYPE_POINTER:
        PRINT_QUOTED_VALUE(ctx, "pointer");
        break;
    case SCC_AST_TYPE_ARRAY:
        PRINT_QUOTED_VALUE(ctx, "array");
        break;
    case SCC_AST_TYPE_FUNCTION:
        PRINT_QUOTED_VALUE(ctx, "function");
        break;
    case SCC_AST_TYPE_STRUCT:
        if (type->record.name) {
            BUILD_TYPE_NAME(ctx, "struct ", type->record.name);
        } else {
            PRINT_QUOTED_VALUE(ctx, "<anonymous struct>");
        }
        break;
    case SCC_AST_TYPE_UNION:
        if (type->record.name) {
            BUILD_TYPE_NAME(ctx, "union ", type->record.name);
        } else {
            PRINT_QUOTED_VALUE(ctx, "<anonymous union>");
        }
        break;
    case SCC_AST_TYPE_ENUM:
        if (type->enumeration.name) {
            BUILD_TYPE_NAME(ctx, "enum ", type->enumeration.name);
        } else {
            PRINT_QUOTED_VALUE(ctx, "anonymous enum");
        }
        break;
    case SCC_AST_TYPE_TYPEDEF:
        PRINT_QUOTED_VALUE(ctx, type->typedef_type.name);
        break;
    default:
        break;
    }

    end_node_dump(ctx);

    // 递归转储子节点
    switch (type->base.type) {
    case SCC_AST_TYPE_POINTER:
        dump_child_node((scc_ast_node_t *)type->pointer.pointee, ctx, true);
        break;
    case SCC_AST_TYPE_ARRAY:
        dump_child_node((scc_ast_node_t *)type->array.element, ctx,
                        type->array.size == NULL);
        if (type->array.size) {
            dump_child_node((scc_ast_node_t *)type->array.size, ctx, true);
        }
        break;
    case SCC_AST_TYPE_STRUCT:
        if (type->enumeration.decl) {
            dump_child_node((scc_ast_node_t *)type->enumeration.decl, ctx,
                            true);
        }
        break;
    case SCC_AST_TYPE_ENUM:
        if (type->record.decl) {
            dump_child_node((scc_ast_node_t *)type->record.decl, ctx, true);
        }
        break;
    case SCC_AST_TYPE_FUNCTION:
        scc_vec_push(ctx->stack, false);
        scc_tree_print_indent(ctx);
        SCC_TREE_DUMP_PRINT_PURE(ctx, ctx->node_color, "%s\n", "ReturnType");
        dump_child_node((scc_ast_node_t *)type->function.return_type, ctx,
                        true);
        (void)scc_vec_pop(ctx->stack);

        scc_vec_push(ctx->stack, true);
        if (scc_vec_size(type->function.param_types) != 0) {
            scc_vec_foreach(type->function.param_types, i) {
                scc_ast_decl_t *param =
                    scc_vec_at(type->function.param_types, i);
                if (param->name) {
                    // FIXME param name
                }
                dump_type_impl(param->param.type, ctx);
            }
        } else {
            scc_tree_print_indent(ctx);
            PRINT_QUOTED_VALUE(ctx, "()");
            scc_tree_dump_printf(ctx, "\n");
        }
        (void)scc_vec_pop(ctx->stack);
        break;
    default:
        break;
    }
}

// 递归转储表达式
static void dump_expr_impl(scc_ast_expr_t *expr, scc_tree_dump_ctx_t *ctx) {
    if (!expr)
        return;

    start_node_dump(&expr->base, ctx);

    // 根据表达式类型输出特定信息
    switch (expr->base.type) {
    case SCC_AST_EXPR_BINARY:
        PRINT_QUOTED_VALUE(ctx, get_op_str(expr->binary.op));
        break;
    case SCC_AST_EXPR_UNARY:
        PRINT_QUOTED_VALUE(ctx, get_op_str(expr->unary.op));
        break;
    case SCC_AST_EXPR_INT_LITERAL:
    case SCC_AST_EXPR_FLOAT_LITERAL:
    case SCC_AST_EXPR_CHAR_LITERAL:
    case SCC_AST_EXPR_STRING_LITERAL:
        PRINT_VALUE(ctx, " %s", expr->literal.lexme);
        break;
    case SCC_AST_EXPR_IDENTIFIER:
        if (expr->identifier.name) {
            PRINT_QUOTED_VALUE(ctx, expr->identifier.name);
        }
        break;
    case SCC_AST_EXPR_SIZE_OF:
    case SCC_AST_EXPR_ALIGN_OF:
        PRINT_QUOTED_VALUE(ctx, (expr->base.type == SCC_AST_EXPR_SIZE_OF)
                                    ? "sizeof"
                                    : "alignof");
        break;
    default:
        break;
    }

    end_node_dump(ctx);

    // 使用辅助函数处理子节点转储
    switch (expr->base.type) {
    case SCC_AST_EXPR_BINARY:
        dump_child_node((scc_ast_node_t *)expr->binary.lhs, ctx, false);
        dump_child_node((scc_ast_node_t *)expr->binary.rhs, ctx, true);
        break;

    case SCC_AST_EXPR_UNARY:
        dump_child_node((scc_ast_node_t *)expr->unary.operand, ctx, true);
        break;

    case SCC_AST_EXPR_COND:
        dump_child_node((scc_ast_node_t *)expr->cond.cond, ctx, false);
        dump_child_node((scc_ast_node_t *)expr->cond.then_expr, ctx, false);
        dump_child_node((scc_ast_node_t *)expr->cond.else_expr, ctx, true);
        break;

    case SCC_AST_EXPR_CALL:
        dump_child_node((scc_ast_node_t *)expr->call.callee, ctx, false);
        // 转储参数
        for (size_t i = 0; i < expr->call.args.size; i++) {
            dump_child_node((scc_ast_node_t *)expr->call.args.data[i], ctx,
                            i == expr->call.args.size - 1);
        }
        break;

    case SCC_AST_EXPR_ARRAY_SUBSCRIPT:
        dump_child_node((scc_ast_node_t *)expr->subscript.array, ctx, false);
        dump_child_node((scc_ast_node_t *)expr->subscript.index, ctx, true);
        break;

    case SCC_AST_EXPR_MEMBER:
    case SCC_AST_EXPR_PTR_MEMBER:
        dump_child_node((scc_ast_node_t *)expr->member.base, ctx, false);
        scc_vec_push(ctx->stack, true);
        scc_tree_print_indent(ctx);
        SCC_TREE_DUMP_PRINT_PURE(
            ctx, ctx->node_color, "%s %s\n",
            expr->base.type == SCC_AST_EXPR_MEMBER ? "Member" : "PtrMember",
            expr->member.name);
        (void)scc_vec_pop(ctx->stack);
        break;

    case SCC_AST_EXPR_CAST:
        dump_child_node((scc_ast_node_t *)expr->cast.type, ctx, false);
        dump_child_node((scc_ast_node_t *)expr->cast.expr, ctx, true);
        break;

    case SCC_AST_EXPR_SIZE_OF:
    case SCC_AST_EXPR_ALIGN_OF:
        if (expr->attr_of.expr) {
            dump_child_node((scc_ast_node_t *)expr->attr_of.expr, ctx, true);
        } else if (expr->attr_of.type) {
            dump_child_node((scc_ast_node_t *)expr->attr_of.type, ctx, true);
        }
        break;

    case SCC_AST_EXPR_LVALUE:
        dump_child_node((scc_ast_node_t *)expr->lvalue.type, ctx, true);
        break;

    case SCC_AST_EXPR_COMPOUND:;
        dump_child_node((scc_ast_node_t *)expr->compound.base, ctx, false);
        if (scc_vec_size(expr->compound.lhs_exprs) !=
            scc_vec_size(expr->compound.rhs_exprs)) {
            LOG_ERROR("compound expr lhs and rhs size not equal");
            break;
        }
        usize size = scc_vec_size(expr->compound.lhs_exprs);
        for (usize i = 0; i < size; i++) {
            dump_child_node(
                (scc_ast_node_t *)scc_vec_at(expr->compound.lhs_exprs, i), ctx,
                false);
            dump_child_node(
                (scc_ast_node_t *)scc_vec_at(expr->compound.rhs_exprs, i), ctx,
                i + 1 == size);
        }
        break;

    case SCC_AST_EXPR_BUILTIN:
        // PRINT_QUOTED_VALUE(ctx, scc_ast_builtin_type_name(expr->builtin));
        break;

    default:
        break;
    }
}

// 递归转储语句
static void dump_stmt_impl(scc_ast_stmt_t *stmt, scc_tree_dump_ctx_t *ctx) {
    if (!stmt)
        return;

    start_node_dump(&stmt->base, ctx);
    // 根据语句类型输出特定信息
    switch (stmt->base.type) {
    case SCC_AST_STMT_IF:
        end_node_dump(ctx);
        dump_child_node((scc_ast_node_t *)stmt->if_stmt.cond, ctx, false);
        dump_child_node((scc_ast_node_t *)stmt->if_stmt.then_stmt, ctx,
                        !stmt->if_stmt.opt_else_stmt);
        if (stmt->if_stmt.opt_else_stmt) {
            dump_child_node((scc_ast_node_t *)stmt->if_stmt.opt_else_stmt, ctx,
                            true);
        }
        return;
    case SCC_AST_STMT_WHILE:
        end_node_dump(ctx);
        dump_child_node((scc_ast_node_t *)stmt->while_stmt.cond, ctx, false);
        dump_child_node((scc_ast_node_t *)stmt->while_stmt.body, ctx, true);
        return;
    case SCC_AST_STMT_DO_WHILE:
        end_node_dump(ctx);
        dump_child_node((scc_ast_node_t *)stmt->while_stmt.body, ctx, false);
        dump_child_node((scc_ast_node_t *)stmt->while_stmt.cond, ctx, true);
        return;
    case SCC_AST_STMT_SWITCH:
        end_node_dump(ctx);
        dump_child_node((scc_ast_node_t *)stmt->switch_stmt.cond, ctx, false);
        dump_child_node((scc_ast_node_t *)stmt->switch_stmt.body, ctx, true);
        return;
    case SCC_AST_STMT_FOR:
        end_node_dump(ctx);
        if (stmt->for_stmt.init) {
            dump_child_node((scc_ast_node_t *)stmt->for_stmt.init, ctx, false);
        }
        if (stmt->for_stmt.cond) {
            dump_child_node((scc_ast_node_t *)stmt->for_stmt.cond, ctx, false);
        }
        if (stmt->for_stmt.incr) {
            dump_child_node((scc_ast_node_t *)stmt->for_stmt.incr, ctx, false);
        }
        dump_child_node((scc_ast_node_t *)stmt->for_stmt.body, ctx, true);
        return;
    case SCC_AST_STMT_RETURN:
        if (stmt->return_stmt.expr) {
            end_node_dump(ctx);
            dump_child_node((scc_ast_node_t *)stmt->return_stmt.expr, ctx,
                            true);
        } else {
            end_node_dump(ctx);
        }
        break;
    case SCC_AST_STMT_GOTO:
        if (stmt->goto_stmt.label) {
            PRINT_VALUE(ctx, " Label: %s", stmt->goto_stmt.label);
        }
        end_node_dump(ctx);
        break;
    case SCC_AST_STMT_LABEL:
        if (stmt->label_stmt.label) {
            PRINT_VALUE(ctx, " %s", stmt->label_stmt.label);
        }
        end_node_dump(ctx);
        dump_child_node((scc_ast_node_t *)stmt->label_stmt.stmt, ctx, true);
        break;
    case SCC_AST_STMT_COMPOUND:
        end_node_dump(ctx);
        scc_vec_foreach(stmt->compound.block_items, i) {
            dump_child_node(
                (scc_ast_node_t *)scc_vec_at(stmt->compound.block_items, i),
                ctx, i + 1 == stmt->compound.block_items.size);
        }
        break;

    case SCC_AST_STMT_EXPR:
        end_node_dump(ctx);
        if (stmt->expr.expr) {
            dump_child_node((scc_ast_node_t *)stmt->expr.expr, ctx, true);
        }
        break;

    case SCC_AST_STMT_CASE:
        end_node_dump(ctx);
        dump_child_node((scc_ast_node_t *)stmt->case_stmt.expr, ctx, false);
        dump_child_node((scc_ast_node_t *)stmt->case_stmt.stmt, ctx, true);
        break;

    case SCC_AST_STMT_BREAK:
    case SCC_AST_STMT_CONTINUE:
        break;

    case SCC_AST_STMT_DEFAULT:
        end_node_dump(ctx);
        dump_child_node((scc_ast_node_t *)stmt->default_stmt.stmt, ctx, true);
        break;

    default:
        LOG_WARN("unknown node type %d", stmt->base.type);
        break;
    }
}

// 递归转储声明
static void dump_decl_impl(scc_ast_decl_t *decl, scc_tree_dump_ctx_t *ctx) {
    if (!decl)
        return;

    start_node_dump(&decl->base, ctx);
    if (decl->name) {
        PRINT_QUOTED_VALUE(ctx, decl->name);
    }

    end_node_dump(ctx);

    // 递归转储子节点
    switch (decl->base.type) {
    case SCC_AST_DECL_LIST:
        scc_vec_foreach(decl->list.vars, i) {
            dump_child_node((scc_ast_node_t *)scc_vec_at(decl->list.vars, i),
                            ctx, i + 1 != scc_vec_size(decl->list.vars));
        }
        break;
    case SCC_AST_DECL_VAR:
        if (decl->var.type) {
            dump_child_node((scc_ast_node_t *)decl->var.type, ctx,
                            decl->var.init == NULL);
            if (decl->var.init) {
                dump_child_node((scc_ast_node_t *)decl->var.init, ctx, true);
            }
        }
        break;

    case SCC_AST_DECL_FUNC:
        if (decl->func.type) {
            dump_child_node((scc_ast_node_t *)decl->func.type, ctx,
                            decl->func.body == null);
            if (decl->func.body) {
                dump_child_node((scc_ast_node_t *)decl->func.body, ctx, true);
            }
        }
        break;

    case SCC_AST_DECL_PARAM:
        if (decl->param.type) {
            dump_child_node((scc_ast_node_t *)decl->param.type, ctx, true);
        }
        break;

    case SCC_AST_DECL_STRUCT:
    case SCC_AST_DECL_UNION:
        scc_vec_foreach(decl->record.fields, i) {
            dump_child_node(
                (scc_ast_node_t *)scc_vec_at(decl->record.fields, i), ctx,
                i + 1 != scc_vec_size(decl->record.fields));
        }
        break;

    case SCC_AST_DECL_ENUM:
        scc_vec_foreach(decl->enumeration.enumerators, i) {
            dump_child_node(
                (scc_ast_node_t *)scc_vec_at(decl->enumeration.enumerators, i),
                ctx, i + 1 != scc_vec_size(decl->enumeration.enumerators));
        }
        break;

    case SCC_AST_DECL_TYPEDEF:
        if (decl->typedef_decl.type) {
            dump_child_node((scc_ast_node_t *)decl->typedef_decl.type, ctx,
                            true);
        }
        break;

    default:
        break;
    }
}

// 递归转储翻译单元
static void dump_unit_impl(scc_ast_translation_unit_t *unit,
                           scc_tree_dump_ctx_t *ctx) {
    if (!unit)
        return;

    start_node_dump(&unit->base, ctx);
    end_node_dump(ctx);
    scc_vec_foreach(unit->declarations, i) {
        dump_child_node((scc_ast_node_t *)scc_vec_at(unit->declarations, i),
                        ctx, i + 1 != scc_vec_size(unit->declarations));
    }
}

void scc_ast_dump_node(scc_tree_dump_ctx_t *ctx, const scc_ast_node_t *node) {
    if (!node)
        return;

    if (SCC_AST_IS_A(scc_ast_expr_t, node)) {
        dump_expr_impl(SCC_AST_CAST_TO(scc_ast_expr_t, node), ctx);
    } else if (SCC_AST_IS_A(scc_ast_stmt_t, node)) {
        dump_stmt_impl(SCC_AST_CAST_TO(scc_ast_stmt_t, node), ctx);
    } else if (SCC_AST_IS_A(scc_ast_decl_t, node)) {
        dump_decl_impl(SCC_AST_CAST_TO(scc_ast_decl_t, node), ctx);
    } else if (SCC_AST_IS_A(scc_ast_type_t, node)) {
        dump_type_impl(SCC_AST_CAST_TO(scc_ast_type_t, node), ctx);
    } else if (SCC_AST_IS_A(scc_ast_translation_unit_t, node)) {
        dump_unit_impl(SCC_AST_CAST_TO(scc_ast_translation_unit_t, node), ctx);
    }
}
