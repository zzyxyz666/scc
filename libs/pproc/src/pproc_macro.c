#include <scc_pproc_log.h>

#include <pproc_macro.h>

// 创建宏对象
scc_pproc_macro_t *scc_pproc_macro_new(const scc_str_t *name,
                                       scc_pproc_macro_type_t type) {
    scc_pproc_macro_t *macro = scc_malloc(sizeof(scc_pproc_macro_t));
    if (!macro) {
        LOG_ERROR("Failed to allocate memory for macro");
        return nullptr;
    }

    macro->name = scc_str_copy(name);
    macro->type = type;
    scc_vec_init(macro->params);
    scc_vec_init(macro->replaces);

    return macro;
}

// 销毁宏对象
void scc_pproc_macro_drop(scc_pproc_macro_t *macro) {
    if (!macro)
        return;

    // 释放参数列表
    for (usize i = 0; i < macro->params.size; ++i) {
        scc_lexer_tok_drop(&scc_vec_at(macro->params, i));
    }
    scc_vec_free(macro->params);

    // 释放替换列表
    for (usize i = 0; i < macro->replaces.size; ++i) {
        scc_lexer_tok_drop(&scc_vec_at(macro->replaces, i));
    }
    scc_vec_free(macro->replaces);

    scc_str_drop(&macro->name);

    scc_free(macro);
}

// 添加对象宏
cbool scc_pproc_add_object_macro(scc_pproc_macro_table_t *macros,
                                 const scc_str_t *name,
                                 const scc_lexer_tok_vec_t *replacement) {
    if (!macros || !name || !replacement)
        return false;

    scc_pproc_macro_t *macro = scc_pproc_macro_new(name, SCC_PP_MACRO_OBJECT);
    if (!macro)
        return false;

    macro->replaces = *replacement;

    // 检查是否已存在同名宏
    scc_pproc_macro_t *existing =
        scc_hashtable_get(&macros->table, &macro->name);
    if (existing) {
        LOG_WARN("Redefining macro: %s", scc_str_as_cstr(&macro->name));
        scc_pproc_macro_drop(existing);
    }

    scc_hashtable_set(&macros->table, &macro->name, macro);
    return true;
}

// 添加函数宏
cbool scc_pproc_add_function_macro(scc_pproc_macro_table_t *macros,
                                   const scc_str_t *name,
                                   const scc_lexer_tok_vec_t *params,
                                   const scc_lexer_tok_vec_t *replacement) {
    if (!macros || !name || !params || !replacement)
        return false;

    scc_pproc_macro_t *macro = scc_pproc_macro_new(name, SCC_PP_MACRO_FUNCTION);
    if (!macro)
        return false;

    // 复制参数列表
    macro->params = *params;
    macro->replaces = *replacement;

    // 检查是否已存在同名宏
    scc_pproc_macro_t *existing =
        scc_hashtable_get(&macros->table, &macro->name);
    if (existing) {
        LOG_WARN("Redefining macro: %s", scc_str_as_cstr(&macro->name));
        scc_pproc_macro_drop(existing);
    }

    scc_hashtable_set(&macros->table, &macro->name, macro);
    return true;
}

/// marco_table

scc_pproc_macro_t *scc_pproc_macro_table_set(scc_pproc_macro_table_t *pp,
                                             scc_pproc_macro_t *macro) {
    Assert(pp != nullptr && macro != nullptr && scc_str_len(&macro->name) != 0);
    scc_pproc_macro_t *old = scc_hashtable_set(&pp->table, &macro->name, macro);
    if (old && old != macro) {
        LOG_WARN("same macro name `%s`", scc_str_as_cstr(&macro->name));
        scc_pproc_macro_drop(old);
    }
    return macro;
}

// 查找宏定义
scc_pproc_macro_t *scc_pproc_macro_table_get(scc_pproc_macro_table_t *pp,
                                             const scc_str_t *name) {
    return scc_hashtable_get(&pp->table, name);
}

// 从预处理器中删除宏
cbool scc_pproc_macro_table_remove(scc_pproc_macro_table_t *pp,
                                   const scc_str_t *name) {
    if (!pp || !name)
        return false;

    scc_pproc_macro_t *macro = scc_hashtable_get(&pp->table, name);
    if (!macro)
        return false;

    scc_hashtable_del(&pp->table, name);
    scc_pproc_macro_drop(macro);
    return true;
}

static u32 hash_func(const void *key, void *userdata) {
    (void)userdata;
    const scc_str_t *string = (const scc_str_t *)key;
    return scc_strhash32(scc_str_as_cstr(string));
}

static int hash_cmp(const void *key1, const void *key2, void *userdata) {
    (void)userdata;
    const scc_str_t *str1 = (const scc_str_t *)key1;
    const scc_str_t *str2 = (const scc_str_t *)key2;

    if (str1->size != str2->size) {
        return str1->size - str2->size;
    }
    return scc_strcmp(scc_str_as_cstr(str1), scc_str_as_cstr(str2));
}

void scc_pproc_marco_table_init(scc_pproc_macro_table_t *macros) {
    Assert(macros != nullptr);
    scc_hashtable_init(&macros->table, hash_func, hash_cmp, nullptr);
}

static int macro_free(const void *key, void *value, void *context) {
    (void)key;
    (void)context;
    scc_pproc_macro_drop(value);
    return 0;
}

void scc_pproc_macro_table_drop(scc_pproc_macro_table_t *macros) {
    Assert(macros != nullptr);
    scc_hashtable_foreach(&macros->table, macro_free, nullptr);
    scc_hashtable_drop(&macros->table);
}
