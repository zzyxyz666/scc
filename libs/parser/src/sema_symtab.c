#include <sema_symtab.h>

void scc_sema_symtab_init(scc_sema_symtab_t *symtab) {
    symtab->root_scope.parent = nullptr;

    scc_hashtable_init(&symtab->root_scope.symbols,
                       (scc_hashtable_hash_func_t)scc_strhash32,
                       (scc_hashtable_equal_func_t)scc_strcmp);
    symtab->current_scope = &symtab->root_scope;
}

void scc_sema_symtab_drop(scc_sema_symtab_t *symtab) {
    while (symtab->current_scope != nullptr) {
        scc_hashtable_drop(&symtab->current_scope->symbols);
        symtab->current_scope = symtab->current_scope->parent;
    }
}

void scc_sema_symtab_enter_scope(scc_sema_symtab_t *symtab) {
    scc_sema_scope_t *scope = scc_malloc(sizeof(scc_sema_scope_t));
    if (scope == nullptr) {
        LOG_FATAL("out of memory");
        return;
    }
    scope->parent = symtab->current_scope;
    scc_hashtable_init(&scope->symbols,
                       (scc_hashtable_hash_func_t)scc_strhash32,
                       (scc_hashtable_equal_func_t)scc_strcmp);
    symtab->current_scope = scope;
}

void scc_sema_symtab_leave_scope(scc_sema_symtab_t *symtab) {
    if (symtab->current_scope == &symtab->root_scope) {
        LOG_ERROR("out of scope");
        return;
    }
    scc_hashtable_drop(&symtab->current_scope->symbols);
    symtab->current_scope = symtab->current_scope->parent;
}

scc_ast_node_t *scc_sema_symtab_add_symbol(scc_sema_symtab_t *symtab,
                                           const char *name,
                                           scc_ast_node_t *ast_node_ref) {
    return scc_hashtable_set(&symtab->current_scope->symbols, name,
                             ast_node_ref);
}

scc_ast_node_t *scc_sema_symtab_lookup_symbol(scc_sema_symtab_t *symtab,
                                              const char *name) {
    scc_ast_node_t *node = nullptr;
    for (scc_sema_scope_t *scope = symtab->current_scope; scope != nullptr;
         scope = scope->parent) {
        node = scc_hashtable_get(&scope->symbols, name);
        if (node != nullptr) {
            return node;
        }
    }
    return nullptr;
}
