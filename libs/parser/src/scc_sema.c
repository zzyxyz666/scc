#include <scc_pos_log.h>
#include <scc_sema.h>
#include <sema_symtab.h>

static void type_callback(void *context, scc_ast_node_kind_t node_type,
                          void *node) {
    scc_sema_symtab_t *sema_symtab = context;
    (void)context;
    (void)node_type;
    (void)node;
    return;
}

static void expr_callback(void *context, scc_ast_node_kind_t node_type,
                          void *node) {
    scc_sema_symtab_t *sema_symtab = context;

    if (node_type == SCC_AST_UNKNOWN || node == nullptr) {
        return;
    }
    scc_ast_expr_t *expr = SCC_AST_CAST_TO(scc_ast_expr_t, node);
    if (node_type == SCC_AST_EXPR_IDENTIFIER) {
        scc_ast_node_t *node =
            scc_sema_symtab_lookup_symbol(sema_symtab, expr->identifier.name);
        if (node == nullptr) {
            SCC_ERROR(expr->base.loc, "sema error: Identifier '%s' not found",
                      expr->identifier.name);
        } else if (!SCC_AST_IS_A(scc_ast_decl_t, node)) {
            SCC_ERROR(expr->base.loc,
                      "sema error: Identifier '%s' is not a variable",
                      expr->identifier.name);
        } else {
            expr->identifier._target = SCC_AST_CAST_TO(scc_ast_decl_t, node);
        }
    }

    return;
}

static void stmt_callback(void *context, scc_ast_node_kind_t node_type,
                          void *node) {
    scc_sema_symtab_t *sema_symtab = context;

    if (node_type == scc_ast_stmt_t_BEGIN) {
        scc_sema_symtab_enter_scope(sema_symtab);
        return;
    } else if (node_type == scc_ast_stmt_t_END) {
        scc_sema_symtab_leave_scope(sema_symtab);
        return;
    }
    if (node_type == SCC_AST_UNKNOWN || node == nullptr) {
        return;
    }
    return;
}

static void decl_callback(void *context, scc_ast_node_kind_t node_type,
                          void *node) {
    scc_sema_symtab_t *sema_symtab = context;

    // Function declaration scope
    if (node_type == scc_ast_decl_t_BEGIN) {
        scc_sema_symtab_enter_scope(sema_symtab);
        return;
    } else if (node_type == scc_ast_decl_t_END) {
        scc_sema_symtab_leave_scope(sema_symtab);
        return;
    }
    if (node_type == SCC_AST_UNKNOWN || node == nullptr) {
        return;
    }
    scc_ast_decl_t *decl = SCC_AST_CAST_TO(scc_ast_decl_t, node);

    scc_ast_type_t *type = scc_malloc(sizeof(scc_ast_type_t));
    Assert(type != nullptr);

    if (node_type == SCC_AST_DECL_STRUCT) {
        scc_ast_type_struct_init(type, decl->name, decl, decl->base.loc);
        // FIXME memory leak
        scc_str_t name = scc_str_from_cstr("$S_");

        if (decl->name == nullptr) {
            decl->name = "<anonymous struct>";
        }
        scc_str_append_cstr(&name, decl->name, scc_strlen(decl->name));
        scc_sema_symtab_add_symbol(sema_symtab, scc_str_as_cstr(&name),
                                   &type->base);
    } else if (node_type == SCC_AST_DECL_UNION) {
        scc_ast_type_union_init(type, decl->name, decl, decl->base.loc);
        scc_str_t name = scc_str_from_cstr("$U_");
        if (decl->name == nullptr) {
            decl->name = "<anonymous union>";
        }
        scc_str_append_cstr(&name, decl->name, scc_strlen(decl->name));
        scc_sema_symtab_add_symbol(sema_symtab, scc_str_as_cstr(&name),
                                   &type->base);
    } else if (node_type == SCC_AST_DECL_ENUM) {
        scc_ast_type_enum_init(type, decl->name, decl, decl->base.loc);
        scc_str_t name = scc_str_from_cstr("$E_");
        if (decl->name == nullptr) {
            decl->name = "<anonymous enum>";
        }
        scc_str_append_cstr(&name, decl->name, scc_strlen(decl->name));
        scc_sema_symtab_add_symbol(sema_symtab, scc_str_as_cstr(&name),
                                   &type->base);

        scc_vec_foreach(decl->record.fields, i) {
            scc_ast_decl_t *enum_decl = scc_vec_at(decl->record.fields, i);
            scc_sema_symtab_add_symbol(sema_symtab, enum_decl->name,
                                       &enum_decl->base);
            // LOG_INFO("enum added %s", enum_decl->name);
        }
    } else if (node_type == SCC_AST_DECL_TYPEDEF) {
        if (decl->name == nullptr) {
            SCC_ERROR(decl->base.loc, "typedef without name");
            return;
        }
        scc_ast_type_typedef_init(type, decl->name, decl, decl->base.loc);
        scc_sema_symtab_add_symbol(sema_symtab, decl->name, &type->base);
    } else if (node_type == SCC_AST_DECL_VAR) {
        scc_sema_symtab_add_symbol(sema_symtab, decl->name, &decl->base);
    } else if (node_type == SCC_AST_DECL_PARAM) {
        if (decl->name == nullptr) {
            if (decl->param.type->base.type == SCC_AST_TYPE_BUILTIN &&
                (decl->param.type->builtin.type ==
                     SCC_AST_BUILTIN_TYPE_VA_LIST ||
                 decl->param.type->builtin.type == SCC_AST_BUILTIN_TYPE_VOID)) {
                return;
            }
            SCC_ERROR(decl->base.loc, "sema error: Parameter must have a name");
            return;
        }
        scc_sema_symtab_add_symbol(sema_symtab, decl->name, &decl->base);
    } else if (node_type == SCC_AST_DECL_FUNC) {
        if (decl->name == nullptr) {
            SCC_ERROR(decl->base.loc, "sema error: Function must have a name");
        } else {
            // FIXME 重名函数...
            scc_sema_symtab_add_symbol(sema_symtab, decl->name, &decl->base);
        }
    }
    return;
}

static scc_ast_type_t *got_type_callback(void *context, const char *name) {
    scc_sema_symtab_t *sema_symtab = context;
    scc_ast_node_t *node = scc_sema_symtab_lookup_symbol(sema_symtab, name);
    if (SCC_AST_IS_A(scc_ast_type_t, node)) {
        scc_ast_type_t *type = scc_malloc(sizeof(scc_ast_type_t));
        *type = *(scc_ast_type_t *)node;
        return type;
    }
    return nullptr;
}

void scc_sema_init(scc_sema_callbacks_t *callbacks) {
    scc_sema_symtab_t *sema_symtab = scc_malloc(sizeof(scc_sema_symtab_t));
    if (sema_symtab == nullptr) {
        LOG_FATAL("out of memory");
        return;
    }
    callbacks->context = sema_symtab;
    callbacks->on_decl = decl_callback;
    callbacks->on_expr = expr_callback;
    callbacks->on_stmt = stmt_callback;
    callbacks->on_type = type_callback;
    callbacks->got_type = got_type_callback;

    scc_sema_symtab_init(sema_symtab);

    // FIXME memory leak
    scc_ast_type_t *type = scc_malloc(sizeof(scc_ast_type_t));
    scc_ast_type_builtin_init(type, SCC_AST_BUILTIN_TYPE_VA_LIST,
                              scc_pos_create());
    scc_sema_symtab_add_symbol(sema_symtab, "__scc_builtin_va_list",
                               &type->base);

    scc_ast_decl_t *decl = scc_malloc(sizeof(scc_ast_decl_t));
    scc_ast_decl_val_init(decl, type, "__scc_builtin__", nullptr,
                          scc_pos_create());
    scc_sema_symtab_add_symbol(sema_symtab, "__func__", &decl->base);

    scc_ast_type_t *built_func_type = scc_malloc(sizeof(scc_ast_type_t));
    scc_ast_type_function_init(built_func_type, nullptr, nullptr,
                               scc_pos_create());
    scc_ast_decl_t *builin_func = scc_malloc(sizeof(scc_ast_decl_t));
    scc_ast_decl_func_init(builin_func, built_func_type, "__scc_builtin_func",
                           nullptr, scc_pos_create());
    scc_sema_symtab_add_symbol(sema_symtab, "__scc_builtin_va_start",
                               &builin_func->base);
    scc_sema_symtab_add_symbol(sema_symtab, "__scc_builtin_va_end",
                               &builin_func->base);
    scc_sema_symtab_add_symbol(sema_symtab, "__scc_builtin_va_arg",
                               &builin_func->base);
    scc_sema_symtab_add_symbol(sema_symtab, "__scc_builtin_va_copy",
                               &builin_func->base);
}

void scc_sema_drop(scc_sema_callbacks_t *callbacks) {
    // FIXME drop obj
    if (callbacks->context) {
        scc_sema_symtab_drop(callbacks->context);
    }
}
