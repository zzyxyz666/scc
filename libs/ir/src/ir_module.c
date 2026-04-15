#include <ir_module.h>

static u32 hash_key(const void *key, void *userdata) { return (u32)(usize)key; }
static int cmp_key(const void *key1, const void *key2, void *userdata) {
    return (u32)(usize)key1 != (u32)(usize)key2;
}

void scc_ir_module_init(scc_ir_module_t *ctx) {
    scc_vec_init(ctx->values);
    scc_vec_init(ctx->types);
    scc_vec_init(ctx->bblocks);
    scc_vec_init(ctx->funcs);
    scc_hashtable_init(&ctx->uid2value, hash_key, cmp_key, nullptr);
    scc_hashtable_init(&ctx->uid2type, hash_key, cmp_key, nullptr);
    scc_hashtable_init(&ctx->uid2bblock, hash_key, cmp_key, nullptr);
    scc_hashtable_init(&ctx->uid2func, hash_key, cmp_key, nullptr);
    // 预留UID 0 作为无效引用
    scc_vec_push(ctx->values, (scc_ir_value_t){0});
    scc_vec_push(ctx->types, (scc_ir_type_t){0});
    scc_vec_push(ctx->bblocks, (scc_ir_bblock_t){0});
    scc_vec_push(ctx->funcs, (scc_ir_func_t){0});
    ctx->value_uid = 1;
    ctx->type_uid = 1;
    ctx->bblock_uid = 1;
    ctx->func_uid = 1;
}

void scc_ir_module_drop(scc_ir_module_t *ctx) {
    // 释放所有实体的内部内存
    for (usize i = 1; i < ctx->values.size; i++) {
        scc_ir_value_t *node = &ctx->values.data[i];
        scc_vec_free(node->used_by);
        if (node->tag == SCC_IR_VALUE_TAG_CALL) {
            scc_vec_free(node->data.call.args);
        }
    }

    for (usize i = 1; i < ctx->types.size; i++) {
        scc_ir_type_t *type = &ctx->types.data[i];
        if (type->tag == SCC_IR_TYPE_FUNC) {
            scc_vec_free(type->data.function.params);
        }
    }

    for (usize i = 1; i < ctx->bblocks.size; i++) {
        scc_ir_bblock_t *bblock = &ctx->bblocks.data[i];
        scc_vec_free(bblock->instrs);
    }

    for (usize i = 1; i < ctx->funcs.size; i++) {
        scc_ir_func_t *func = &ctx->funcs.data[i];
        scc_vec_free(func->params);
        scc_vec_free(func->bblocks);
    }

    scc_vec_free(ctx->values);
    scc_vec_free(ctx->types);
    scc_vec_free(ctx->bblocks);
    scc_vec_free(ctx->funcs);
    scc_hashtable_drop(&ctx->uid2value);
    scc_hashtable_drop(&ctx->uid2type);
    scc_hashtable_drop(&ctx->uid2bblock);
    scc_hashtable_drop(&ctx->uid2func);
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

scc_ir_type_ref_t scc_ir_module_add_type(scc_ir_module_t *ctx,
                                         const scc_ir_type_t *type) {
    CREATE_ENTITY(ctx, ctx->types, type_uid, type, uid2type);
}

scc_ir_value_ref_t scc_ir_module_add_value(scc_ir_module_t *ctx,
                                           const scc_ir_value_t *node) {
    CREATE_ENTITY(ctx, ctx->values, value_uid, node, uid2value);
}

scc_ir_bblock_ref_t scc_ir_module_add_bblock(scc_ir_module_t *ctx,
                                             const scc_ir_bblock_t *bblock) {
    CREATE_ENTITY(ctx, ctx->bblocks, bblock_uid, bblock, uid2bblock);
}

scc_ir_func_ref_t scc_ir_module_add_func(scc_ir_module_t *ctx,
                                         const scc_ir_func_t *func) {
    CREATE_ENTITY(ctx, ctx->funcs, func_uid, func, uid2func);
}

// 辅助宏：从哈希表获取索引
#define GET_ENTITY_INDEX(ctx, ref, hashtable)                                  \
    ((usize)scc_hashtable_get(&(ctx)->hashtable, (void *)(usize)ref))

scc_ir_type_t *scc_ir_module_get_type(scc_ir_module_t *ctx,
                                      scc_ir_type_ref_t ref) {
    if (ref == 0)
        return nullptr;
    usize idx = GET_ENTITY_INDEX(ctx, ref, uid2type);
    if (idx >= ctx->types.size)
        return nullptr;
    return &ctx->types.data[idx];
}

scc_ir_value_t *scc_ir_module_get_value(scc_ir_module_t *ctx,
                                        scc_ir_value_ref_t ref) {
    if (ref == 0)
        return nullptr;
    usize idx = GET_ENTITY_INDEX(ctx, ref, uid2value);
    if (idx >= ctx->values.size)
        return nullptr;
    return &ctx->values.data[idx];
}

scc_ir_bblock_t *scc_ir_module_get_bblock(scc_ir_module_t *ctx,
                                          scc_ir_bblock_ref_t ref) {
    if (ref == 0)
        return nullptr;
    usize idx = GET_ENTITY_INDEX(ctx, ref, uid2bblock);
    if (idx >= ctx->bblocks.size)
        return nullptr;
    return &ctx->bblocks.data[idx];
}

scc_ir_func_t *scc_ir_module_get_func(scc_ir_module_t *ctx,
                                      scc_ir_func_ref_t ref) {
    if (ref == 0)
        return nullptr;
    usize idx = GET_ENTITY_INDEX(ctx, ref, uid2func);
    if (idx >= ctx->funcs.size)
        return nullptr;
    return &ctx->funcs.data[idx];
}
