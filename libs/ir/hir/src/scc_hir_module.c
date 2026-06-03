#include <scc_hir_layout.h>
#include <scc_hir_module.h>

void scc_hir_module_init(scc_hir_module_t *ctx, const scc_type_abi_t *abi) {
    scc_cfg_module_init(&ctx->cfg_module);
    Assert(abi != nullptr);
    ctx->abi = abi;

    scc_vec_init(ctx->values);
    scc_vec_init(ctx->types);
    scc_hashtable_usize_init(&ctx->uid2value);
    scc_hashtable_usize_init(&ctx->uid2type);
    // 预留UID 0 作为无效引用
    scc_vec_push(ctx->values, (scc_hir_value_t){0});
    scc_vec_push(ctx->types, (scc_hir_type_t){0});
    ctx->value_uid = 1;
    ctx->type_uid = 1;

    scc_vec_init(ctx->funcs_meta);
    scc_vec_init(ctx->bblock_meta);
}

void scc_hir_module_drop(scc_hir_module_t *ctx) {
    // 释放函数元数据
    for (usize i = 0; i < ctx->funcs_meta.size; i++) {
        scc_free(ctx->funcs_meta.data[i]);
    }
    scc_vec_free(ctx->funcs_meta);

    // 释放基本块元数据
    for (usize i = 0; i < ctx->bblock_meta.size; i++) {
        scc_free(ctx->bblock_meta.data[i]);
    }
    scc_vec_free(ctx->bblock_meta);

    scc_cfg_module_drop(&ctx->cfg_module);

    // 释放所有实体的内部内存
    for (usize i = 1; i < ctx->values.size; i++) {
        scc_hir_value_t *node = &ctx->values.data[i];
        scc_vec_free(node->used_by);
        if (node->tag == SCC_HIR_VALUE_TAG_CALL) {
            scc_vec_free(node->data.call.args);
        }
    }

    for (usize i = 1; i < ctx->types.size; i++) {
        scc_hir_type_t *type = &ctx->types.data[i];
        switch (type->tag) {
        case SCC_HIR_TYPE_FUNC:
            scc_vec_free(type->data.function.params);
            break;
        case SCC_HIR_TYPE_STRUCT:
        case SCC_HIR_TYPE_UNION:
            scc_vec_free(type->data.aggregate.fields);
            break;
        default:
            break;
        }
    }

    scc_vec_free(ctx->values);
    scc_vec_free(ctx->types);
    scc_hashtable_drop(&ctx->uid2value);
    scc_hashtable_drop(&ctx->uid2type);
}

// 辅助宏：创建实体并添加到哈希表
#define CREATE_ENTITY(ctx, vec, uid, data, hashtable)                          \
    do {                                                                       \
        /* 分配新UID */                                                        \
        unsigned new_uid = (ctx)->uid++;                                       \
        /* 添加到哈希表 */                                                     \
        scc_hashtable_set(&(ctx)->hashtable, (const void *)(usize)new_uid,     \
                          (void *)(usize)(scc_vec_size(vec)));                 \
        /* 添加到向量 */                                                       \
        scc_vec_push((vec), *(data));                                          \
        return new_uid;                                                        \
    } while (0)

scc_hir_type_ref_t scc_hir_module_add_type(scc_hir_module_t *ctx,
                                           const scc_hir_type_t *type) {
    CREATE_ENTITY(ctx, ctx->types, type_uid, type, uid2type);
}

scc_hir_value_ref_t scc_hir_module_add_value(scc_hir_module_t *ctx,
                                             const scc_hir_value_t *node) {
    CREATE_ENTITY(ctx, ctx->values, value_uid, node, uid2value);
}

scc_hir_bblock_ref_t scc_hir_module_add_bblock(scc_hir_module_t *ctx,
                                               const scc_hir_bblock_t *bblock) {
    scc_hir_bblock_ref_t ref =
        scc_cfg_module_add_bblock(&ctx->cfg_module, bblock);
    // TODO
    return ref;
}

scc_hir_func_ref_t scc_hir_module_add_func(scc_hir_module_t *ctx,
                                           const scc_hir_func_t *func) {
    scc_hir_func_ref_t ref = scc_cfg_module_add_func(&ctx->cfg_module, func);
    scc_vec_push(ctx->funcs_meta, func->meta);
    return ref;
}

// 辅助宏：从哈希表获取索引
#define GET_ENTITY_INDEX(ctx, ref, hashtable)                                  \
    ((usize)scc_hashtable_get(&(ctx)->hashtable, (void *)(usize)ref))

scc_hir_type_t *scc_hir_module_get_type(scc_hir_module_t *ctx,
                                        scc_hir_type_ref_t ref) {
    if (ref == 0)
        return nullptr;
    usize idx = GET_ENTITY_INDEX(ctx, ref, uid2type);
    if (idx >= ctx->types.size)
        return nullptr;
    return &ctx->types.data[idx];
}

scc_hir_value_t *scc_hir_module_get_value(scc_hir_module_t *ctx,
                                          scc_hir_value_ref_t ref) {
    if (ref == 0)
        return nullptr;
    usize idx = GET_ENTITY_INDEX(ctx, ref, uid2value);
    if (idx >= ctx->values.size)
        return nullptr;
    return &ctx->values.data[idx];
}

scc_hir_bblock_t *scc_hir_module_get_bblock(scc_hir_module_t *ctx,
                                            scc_hir_bblock_ref_t ref) {
    return scc_cfg_module_unsafe_get_bblock(&ctx->cfg_module, ref);
}

scc_hir_func_t *scc_hir_module_get_func(scc_hir_module_t *ctx,
                                        scc_hir_func_ref_t ref) {
    return scc_cfg_module_unsafe_get_func(&ctx->cfg_module, ref);
}

usize scc_hir_module_type_size(scc_hir_module_t *ctx, scc_hir_type_ref_t ref) {
    Assert(ref != 0);
    return scc_hir_type_size(ctx, ref, ctx->abi);
}
