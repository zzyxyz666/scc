#include <scc_ast.h>

static scc_ast_canon_type_t *alloc_canonical_type(scc_ast_module_t *module) {
    scc_ast_canon_type_t *type = scc_malloc(sizeof(scc_ast_canon_type_t));
    if (type == nullptr) {
        Panic("alloc_canonical_type: malloc failed");
    }
    scc_vec_push(module->canonical_type_pool, type);
    return type;
}

void scc_ast_module_init(scc_ast_module_t *module) {
    scc_vec_init(module->canonical_type_pool);
    scc_vec_init(module->all_nodes);
    scc_strpool_init(&module->name_pool);

    for (int i = 0; i < SCC_AST_BUILTIN_TYPE_COUNT; i += 1) {
        scc_ast_canon_type_t *t = alloc_canonical_type(module);
        t->builtin.type = (scc_ast_builtin_type_t)i;
        module->builtin_types[i] = t;
    }
}

void scc_ast_module_drop(scc_ast_module_t *module) {
    scc_vec_foreach(module->canonical_type_pool, i) {
        scc_free(module->canonical_type_pool.data[i]);
    }
    scc_vec_foreach(module->all_nodes, i) { scc_free(module->all_nodes.data[i]); }
    scc_vec_free(module->canonical_type_pool);
    scc_strpool_drop(&module->name_pool);
}

scc_ast_canon_type_t *
scc_ast_module_get_builtin_type(scc_ast_module_t *module,
                                scc_ast_builtin_type_t kind) {
    assert(kind < SCC_AST_BUILTIN_TYPE_COUNT &&
           kind > SCC_AST_BUILTIN_TYPE_UNKNOWN);
    return module->builtin_types[kind];
}

scc_ast_canon_type_t *scc_ast_module_alloc_type(scc_ast_module_t *module) {
    return alloc_canonical_type(module);
}

const char *scc_ast_module_intern(scc_ast_module_t *module, const char *str) {
    if (str == nullptr)
        return nullptr;
    return scc_strpool_intern(&module->name_pool, str);
}
