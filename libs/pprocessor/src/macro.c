#include <pp_macro.h>

// 创建宏对象
scc_pp_macro_t *scc_pp_macro_create(const scc_cstring_t *name,
                                    scc_pp_macro_type_t type) {
    scc_pp_macro_t *macro = scc_malloc(sizeof(scc_pp_macro_t));
    if (!macro) {
        LOG_ERROR("Failed to allocate memory for macro");
        return null;
    }

    macro->name = scc_cstring_from_cstr(scc_cstring_as_cstr(name));
    macro->type = type;
    scc_vec_init(macro->params);
    scc_vec_init(macro->replaces);

    return macro;
}

// 销毁宏对象
void scc_pp_macro_drop(scc_pp_macro_t *macro) {
    if (!macro)
        return;

    scc_cstring_free(&macro->name);

    // 释放参数列表
    for (usize i = 0; i < macro->params.size; ++i) {
        scc_cstring_free(&scc_vec_at(macro->params, i));
    }
    scc_vec_free(macro->params);

    // 释放替换列表
    for (usize i = 0; i < macro->replaces.size; ++i) {
        scc_cstring_free(&scc_vec_at(macro->replaces, i));
    }
    scc_vec_free(macro->replaces);

    scc_free(macro);
}

// // 压缩空白字符
// scc_cstring_t scc_pp_compress_whitespace(const scc_pp_macro_list_t *tokens) {
//     scc_cstring_t combined = scc_cstring_new();
//     cbool last_was_space = false;

//     for (usize i = 0; i < tokens->size; ++i) {
//         scc_cstring_t *token = &scc_vec_at(*tokens, i);
//         const char *str = scc_cstring_as_cstr(token);
//         usize len = scc_cstring_len(token);

//         for (usize j = 0; j < len; ++j) {
//             char ch = str[j];
//             if (ch == ' ' || ch == '\t') {
//                 if (!last_was_space && !scc_cstring_is_empty(&combined)) {
//                     scc_cstring_append_ch(&combined, ' ');
//                     last_was_space = true;
//                 }
//             } else {
//                 scc_cstring_append_ch(&combined, ch);
//                 last_was_space = false;
//             }
//         }

//         // 在 token 之间添加一个空格（除非已经是空格）
//         if (i + 1 < tokens->size && !last_was_space &&
//             !scc_cstring_is_empty(&combined)) {
//             scc_cstring_append_ch(&combined, ' ');
//             last_was_space = true;
//         }
//     }

//     // 去除尾随空格
//     while (!scc_cstring_is_empty(&combined) &&
//            (combined.data[combined.size - 1] == ' ' ||
//             combined.data[combined.size - 1] == '\t')) {
//         combined.size--;
//     }

//     return combined;
// }

// 添加对象宏
cbool scc_pp_add_object_macro(scc_macro_table_t *macros,
                              const scc_cstring_t *name,
                              const scc_pp_macro_list_t *replacement) {
    if (!macros || !name || !replacement)
        return false;

    scc_pp_macro_t *macro = scc_pp_macro_create(name, SCC_PP_MACRO_OBJECT);
    if (!macro)
        return false;

    // if (replacement->size > 0) {
    //     scc_cstring_t combined = scc_pp_compress_whitespace(replacement);
    //     scc_vec_push(macro->replaces, combined);
    //     // 释放原始 tokens
    //     for (usize i = 0; i < replacement->size; ++i) {
    //         scc_cstring_free(&scc_vec_at(*replacement, i));
    //     }
    // }
    macro->replaces = *replacement;

    // 检查是否已存在同名宏
    scc_pp_macro_t *existing = scc_hashtable_get(&macros->table, &macro->name);
    if (existing) {
        LOG_WARN("Redefining macro: %s", scc_cstring_as_cstr(&macro->name));
        scc_pp_macro_drop(existing);
    }

    scc_hashtable_set(&macros->table, &macro->name, macro);
    return true;
}

// 添加函数宏
cbool scc_pp_add_function_macro(scc_macro_table_t *macros,
                                const scc_cstring_t *name,
                                const scc_pp_macro_list_t *params,
                                const scc_pp_macro_list_t *replacement) {
    if (!macros || !name || !params || !replacement)
        return false;

    scc_pp_macro_t *macro = scc_pp_macro_create(name, SCC_PP_MACRO_FUNCTION);
    if (!macro)
        return false;

    // 复制参数列表
    macro->params = *params;
    macro->replaces = *replacement;

    // if (replacement->size > 0) {
    //     // 函数宏直接存储替换文本
    //     scc_cstring_t combined = scc_pp_compress_whitespace(replacement);
    //     scc_vec_push(macro->replaces, combined);

    //     // 释放原始 tokens
    //     for (usize i = 0; i < replacement->size; ++i) {
    //         scc_cstring_free(&scc_vec_at(*replacement, i));
    //     }
    // }

    // 检查是否已存在同名宏
    scc_pp_macro_t *existing = scc_hashtable_get(&macros->table, &macro->name);
    if (existing) {
        LOG_WARN("Redefining macro: %s", scc_cstring_as_cstr(&macro->name));
        scc_pp_macro_drop(existing);
    }

    scc_hashtable_set(&macros->table, &macro->name, macro);
    return true;
}

// 查找宏定义
scc_pp_macro_t *scc_pp_find_macro(scc_macro_table_t *pp, scc_cstring_t *name) {
    return scc_hashtable_get(&pp->table, name);
}

// 从预处理器中删除宏
cbool scc_pp_remove_macro(scc_macro_table_t *pp, const scc_cstring_t *name) {
    if (!pp || !name)
        return false;

    scc_pp_macro_t *macro = scc_hashtable_get(&pp->table, name);
    if (!macro)
        return false;

    scc_hashtable_del(&pp->table, name);
    scc_pp_macro_drop(macro);
    return true;
}

/// marco_table

static u32 hash_func(const void *key) {
    const scc_cstring_t *string = (const scc_cstring_t *)key;
    return scc_strhash32(scc_cstring_as_cstr(string));
}

static int hash_cmp(const void *key1, const void *key2) {
    const scc_cstring_t *str1 = (const scc_cstring_t *)key1;
    const scc_cstring_t *str2 = (const scc_cstring_t *)key2;

    if (str1->size != str2->size) {
        return str1->size - str2->size;
    }
    return scc_strcmp(scc_cstring_as_cstr(str1), scc_cstring_as_cstr(str2));
}

void scc_pp_marco_table_init(scc_macro_table_t *macros) {
    Assert(macros != null);
    macros->table.hash_func = hash_func;
    macros->table.key_cmp = hash_cmp;
    scc_hashtable_init(&macros->table);
}

static int macro_free(const void *key, void *value, void *context) {
    (void)key;
    (void)context;
    scc_pp_macro_drop(value);
    return 0;
}

void scc_pp_macro_table_drop(scc_macro_table_t *macros) {
    Assert(macros != null);
    scc_hashtable_foreach(&macros->table, macro_free, null);
    scc_hashtable_drop(&macros->table);
}
