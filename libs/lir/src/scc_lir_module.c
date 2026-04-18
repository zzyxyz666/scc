#include <scc_lir_module.h>

static void scc_lir_func_drop(scc_lir_func_t *func) {
    if (!func)
        return;

    /* 释放每个基本块内的指令向量 */
    for (usize i = 0; i < scc_vec_size(func->bblocks); ++i) {
        scc_lir_bblock_t *bb = &func->bblocks.data[i];
        scc_vec_free(bb->ins);
    }
    scc_vec_free(func->bblocks);
    scc_hashtable_drop(&func->bb_map);
    scc_free(func);
}

static scc_lir_symbol_t *lookup_symbol(const scc_lir_module_t *module,
                                       const char *name) {
    if (!module || !name)
        return nullptr;
    /* 注意：scc_hashtable_get 返回的是 (void*) 存储的 usize 索引 */
    void *idx_val =
        scc_hashtable_get((scc_hashtable_t *)&module->symbol_map, (void *)name);
    if (!idx_val)
        return nullptr;
    usize idx = (usize)idx_val;
    if (idx >= scc_vec_size(module->symbols))
        return nullptr;
    return &module->symbols.data[idx];
}

void scc_lir_module_init(scc_lir_module_t *module) {
    scc_vec_init(module->funcs);
    scc_vec_init(module->symbols);
    scc_hashtable_cstr_init(&module->symbol_map);

    // /* 预留索引 0 作为无效 func_id */
    // scc_vec_push(module->funcs, nullptr);
    scc_vec_push(module->symbols, (scc_lir_symbol_t){0});
}

void scc_lir_module_drop(scc_lir_module_t *module) {
    /* 释放所有函数对象 */
    for (usize i = 0; i < scc_vec_size(module->funcs); ++i) {
        scc_lir_func_drop(module->funcs.data[i]);
    }
    scc_vec_free(module->funcs);

    /* 释放数据符号中动态分配的初始化数据 */
    for (usize i = 0; i < scc_vec_size(module->symbols); ++i) {
        scc_lir_symbol_t *sym = &module->symbols.data[i];
        if ((sym->kind == SCC_LIR_SYMBOL_DATA) && sym->data.init_data) {
            scc_free(sym->data.init_data);
        }
    }
    scc_vec_free(module->symbols);

    scc_hashtable_drop(&module->symbol_map);
}

static const scc_lir_symbol_t *register_symbol(scc_lir_module_t *module,
                                               scc_lir_symbol_t *sym) {
    /* 检查是否已存在同名符号 */
    void *existing = scc_hashtable_get(&module->symbol_map, (void *)sym->name);
    if (existing) {
        LOG_ERROR("symbol '%s' already defined", sym->name);
        return nullptr;
    }

    usize idx = scc_vec_size(module->symbols);
    scc_vec_push(module->symbols, *sym);
    scc_hashtable_set(&module->symbol_map, (void *)sym->name, (void *)idx);
    return &scc_vec_at(module->symbols, idx);
}

const scc_lir_symbol_t *scc_lir_module_add_func_def(scc_lir_module_t *module,
                                                    scc_lir_func_t *func) {
    if (!module || !func || !func->name)
        return nullptr;

    scc_vec_push(module->funcs, func);

    scc_lir_symbol_t *func_decl_sym = lookup_symbol(module, (void *)func->name);
    if (func_decl_sym) {
        if (func_decl_sym->kind != SCC_LIR_SYMBOL_FUNC ||
            func_decl_sym->func.func != nullptr) {
            Panic("Symbol already exists");
        }
        func_decl_sym->func.func = func;
        return func_decl_sym;
    }

    /* 构建符号 */
    scc_lir_symbol_t sym = {.name = func->name,
                            .kind = SCC_LIR_SYMBOL_FUNC,
                            .attr = func->attr,
                            .func.func = func};

    const scc_lir_symbol_t *result = register_symbol(module, &sym);
    if (!result) {
        /* 符号冲突：回滚函数添加并释放 func */
        module->funcs.size--;
        scc_lir_func_drop(func);
        return nullptr;
    }
    return result;
}

const scc_lir_symbol_t *scc_lir_module_add_func_decl(scc_lir_module_t *module,
                                                     const char *name,
                                                     scc_lir_attr_t attr) {
    if (!module || !name)
        return nullptr;

    scc_lir_symbol_t sym = {.name = name,
                            .kind = SCC_LIR_SYMBOL_FUNC,
                            .attr = attr,
                            .func.func = nullptr};

    return register_symbol(module, &sym);
}

const scc_lir_symbol_t *
scc_lir_module_add_data(scc_lir_module_t *module, const char *name,
                        scc_lir_symbol_kind_t kind, const u8 *init_data,
                        usize size, u32 align, scc_lir_attr_t attr) {
    if (!module || !name)
        return nullptr;
    if (kind != SCC_LIR_SYMBOL_DATA && kind != SCC_LIR_SYMBOL_EXTERN)
        return nullptr;

    scc_lir_symbol_t sym = {
        .name = name,
        .kind = kind,
        .attr = attr,
        .data = {.init_data = nullptr, .size = size, .align = align}};

    /* 对于数据定义，复制初始化数据（若有） */
    if (kind == SCC_LIR_SYMBOL_DATA && init_data && size > 0) {
        sym.data.init_data = scc_malloc(size);
        if (!sym.data.init_data) {
            LOG_FATAL("out of memory for data symbol '%s'", name);
        }
        scc_memcpy(sym.data.init_data, init_data, size);
    } else if (kind == SCC_LIR_SYMBOL_DATA && !init_data) {
        /* 零初始化：分配并清零 */
        sym.data.init_data = scc_calloc(1, size);
        if (!sym.data.init_data) {
            LOG_FATAL("out of memory for data symbol '%s'", name);
        }
    }

    const scc_lir_symbol_t *result = register_symbol(module, &sym);
    if (!result) {
        /* 冲突时释放已分配的数据 */
        scc_free(sym.data.init_data);
        return nullptr;
    }
    return result;
}

const scc_lir_symbol_t *
scc_lir_module_lookup_symbol(const scc_lir_module_t *module, const char *name) {
    return lookup_symbol(module, name);
}

scc_lir_func_t *scc_lir_module_get_func(const scc_lir_module_t *module,
                                        unsigned func_id) {
    if (!module || func_id == 0 || func_id >= scc_vec_size(module->funcs))
        return nullptr;
    return module->funcs.data[func_id];
}