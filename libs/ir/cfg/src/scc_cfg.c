#include <scc_cfg.h>

void scc_cfg_module_init(scc_cfg_module_t *module) {
    scc_vec_init(module->bblocks);
    scc_vec_init(module->funcs);
    scc_vec_init(module->symbols);
    scc_hashtable_cstr_init(&module->symbol_map);

    // 0 for null
    scc_vec_push(module->bblocks, (scc_cfg_bblock_t){0});
    scc_vec_push(module->funcs, (scc_cfg_func_t){0});
    scc_vec_push(module->symbols, (scc_cfg_symbol_t){0});
}

void scc_cfg_module_drop(scc_cfg_module_t *module) {
    scc_vec_free(module->bblocks);
    scc_vec_free(module->funcs);
    scc_vec_free(module->symbols);
    scc_hashtable_drop(&module->symbol_map);
}

scc_cfg_func_id_t scc_cfg_module_add_func(scc_cfg_module_t *module,
                                          const scc_cfg_func_t *func) {
    scc_cfg_func_id_t id = scc_vec_size(module->funcs);
    scc_vec_push(module->funcs, *func);
    Assert(id != SCC_CFG_ID_nullptr);
    return id;
}

scc_cfg_func_t *scc_cfg_module_unsafe_get_func(const scc_cfg_module_t *module,
                                               scc_cfg_func_id_t id) {
    if (id == SCC_CFG_ID_nullptr) {
        Panic("nullptr func id");
    }
    if (id >= scc_vec_size(module->funcs)) {
        Panic("invalid func id");
    }
    return &scc_vec_at(module->funcs, id);
}

scc_cfg_bblock_id_t scc_cfg_module_add_bblock(scc_cfg_module_t *module,
                                              const scc_cfg_bblock_t *bblock) {
    scc_cfg_bblock_id_t id = scc_vec_size(module->bblocks);
    scc_cfg_bblock_t bblock_ = *bblock;
    bblock_.id = id;
    scc_vec_push(module->bblocks, bblock_);
    Assert(id != SCC_CFG_ID_nullptr);
    return id;
}

scc_cfg_bblock_t *
scc_cfg_module_unsafe_get_bblock(const scc_cfg_module_t *module,
                                 scc_cfg_bblock_id_t id) {
    if (id == SCC_CFG_ID_nullptr) {
        Panic("nullptr bblocks id");
    }
    if (id >= scc_vec_size(module->bblocks)) {
        Panic("invalid bblocks id");
    }
    return &scc_vec_at(module->bblocks, id);
}

scc_cfg_symbol_id_t scc_cfg_module_add_symbol(scc_cfg_module_t *module,
                                              const scc_cfg_symbol_t *symbol) {
    scc_cfg_func_id_t id = scc_vec_size(module->symbols);
    scc_vec_push(module->symbols, *symbol);
    Assert(id != SCC_CFG_ID_nullptr);
    scc_hashtable_set(&module->symbol_map, symbol->name, (void *)(usize)id);
    return id;
}

scc_cfg_symbol_t *
scc_cfg_module_unsafe_get_symbol(const scc_cfg_module_t *module,
                                 scc_cfg_symbol_id_t id) {
    if (id == SCC_CFG_ID_nullptr) {
        Panic("nullptr symbol id");
    }
    if (id >= scc_vec_size(module->symbols)) {
        Panic("invalid symbol id");
    }
    return &scc_vec_at(module->symbols, id);
}

scc_cfg_symbol_id_t scc_cfg_module_lookup_symbol(const scc_cfg_module_t *module,
                                                 const char *name) {
    return (scc_cfg_symbol_id_t)(usize)scc_hashtable_get(&module->symbol_map,
                                                         name);
}

void scc_cfg_bblock_add_pred(scc_cfg_bblock_t *bb,
                             scc_cfg_bblock_id_t pred_id) {
    (void)bb;
    (void)pred_id;
}

void scc_cfg_bblock_remove_pred(scc_cfg_bblock_t *bb,
                                scc_cfg_bblock_id_t pred_id) {
    (void)bb;
    (void)pred_id;
}

void scc_cfg_bblock_clear_pred(scc_cfg_bblock_t *bb) { (void)bb; }

void scc_cfg_bblock_add_succ(scc_cfg_bblock_t *bb,
                             scc_cfg_bblock_id_t succ_id) {
    (void)bb;
    (void)succ_id;
}

void scc_cfg_bblock_remove_succ(scc_cfg_bblock_t *bb,
                                scc_cfg_bblock_id_t succ_id) {
    (void)bb;
    (void)succ_id;
}

void scc_cfg_bblock_clear_succs(scc_cfg_bblock_t *bb) { (void)bb; }
