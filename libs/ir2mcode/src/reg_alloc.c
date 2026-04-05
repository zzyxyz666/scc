#include <reg_alloc.h>
#include <type_manager.h>

u32 hash_func(const void *key) { return (usize)key; }
int equal_func(const void *key1, const void *key2) {
    return (usize)key1 - (usize)key2;
}

void scc_reg_alloc_init(scc_reg_alloc_t *ctx, scc_reg_alloc_func_t func,
                        scc_ir_module_t *ir_module) {
    ctx->gpr_caller_saved = 0;
    ctx->gpr_callee_saved = 0;
    ctx->ir_module = ir_module;
    ctx->reg_alloc_func = func;

    ctx->alloc_stack_size = 0;
    ctx->init_stack_size = 0;
    scc_vec_init(ctx->reg_loc_vec);
    scc_hashtable_init(&ctx->node_ref2reg_loc, hash_func, equal_func);
}

scc_hashtable_t *scc_reg_alloc_with_stack(scc_reg_alloc_t *ctx,
                                          scc_ir_func_t *func) {
    ctx->alloc_stack_size = ctx->init_stack_size;
    scc_hashtable_drop(&ctx->node_ref2reg_loc);
    scc_vec_free(ctx->reg_loc_vec);
    scc_vec_init(ctx->reg_loc_vec);
    scc_reg_loc_t loc;

    scc_vec_foreach(func->params, i) {
        scc_ir_value_ref_t node_ref = scc_vec_at(func->params, i);
        loc.kind = SCC_REG_KIND_FUNC_ARG;
        loc.idx = i;
        ctx->alloc_stack_size += 8;
        scc_hashtable_set(&ctx->node_ref2reg_loc, (void *)(usize)node_ref,
                          (void *)scc_vec_size(ctx->reg_loc_vec));
        break;
    }
    scc_vec_foreach(func->bblocks, i) {
        scc_ir_bblock_ref_t bblock_ref = scc_vec_at(func->bblocks, i);
        scc_ir_bblock_t *bblock =
            scc_ir_module_get_bblock(ctx->ir_module, bblock_ref);
        Assert(bblock != nullptr);
        scc_vec_foreach(bblock->instrs, j) {
            scc_ir_value_ref_t node_ref = scc_vec_at(bblock->instrs, j);
            scc_ir_value_t *node =
                scc_ir_module_get_value(ctx->ir_module, node_ref);
            Assert(node != nullptr);
            loc.kind = SCC_REG_KIND_UNDEF;
            switch (node->tag) {
            case SCC_IR_VALUE_TAG_LOAD:
            case SCC_IR_VALUE_TAG_OP:
            case SCC_IR_VALUE_TAG_GET_PTR:
            case SCC_IR_VALUE_TAG_GET_ELEM_PTR: {
                loc.kind = SCC_REG_KIND_STACK;
                loc.idx = ctx->alloc_stack_size;

                ctx->alloc_stack_size += 8;
                scc_vec_push(ctx->reg_loc_vec, loc);
                scc_hashtable_set(&ctx->node_ref2reg_loc,
                                  (void *)(usize)node_ref,
                                  (void *)scc_vec_size(ctx->reg_loc_vec));
                break;
            }
            case SCC_IR_VALUE_TAG_ALLOC: {
                // 为 alloc 分配栈偏移，但不作为普通值存储
                loc.kind =
                    SCC_REG_KIND_STACK_ADDR; // 实际不需要存储到 reg_loc_vec
                scc_ir_type_t *type =
                    scc_ir_module_get_type(ctx->ir_module, node->type);
                Assert(type != nullptr);
                loc.idx = ctx->alloc_stack_size;
                Assert(type->tag == SCC_IR_TYPE_PTR);
                int len = scc_ir2mcode_type_width(
                    ctx->ir_module,
                    scc_ir_module_get_type(ctx->ir_module,
                                           type->data.pointer.base));
                len = len % 8 == 0 ? len : len + 8 - len % 8;
                ctx->alloc_stack_size += len;

                // 记录偏移
                scc_vec_push(ctx->reg_loc_vec, loc);
                scc_hashtable_set(&ctx->node_ref2reg_loc,
                                  (void *)(usize)node_ref,
                                  (void *)scc_vec_size(ctx->reg_loc_vec));
                break;
            }
            case SCC_IR_VALUE_TAG_CALL: {
                // 处理返回值
                scc_ir_type_t *func_type =
                    scc_ir_module_get_type(ctx->ir_module, func->type);
                Assert(func_type);
                scc_ir_type_t *ret_type = scc_ir_module_get_type(
                    ctx->ir_module, func_type->data.function.ret_type);
                if (ret_type && ret_type->tag != SCC_IR_TYPE_void) {
                    loc.kind = SCC_REG_KIND_STACK;
                    loc.idx = ctx->alloc_stack_size;
                    ctx->alloc_stack_size += 8;
                    scc_vec_push(ctx->reg_loc_vec, loc);
                    scc_hashtable_set(&ctx->node_ref2reg_loc,
                                      (void *)(usize)node_ref,
                                      (void *)scc_vec_size(ctx->reg_loc_vec));
                }
                break;
            }
            default:
                break;
            }
        }
    }
    return &ctx->node_ref2reg_loc;
}
