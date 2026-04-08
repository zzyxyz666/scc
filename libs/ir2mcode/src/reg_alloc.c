#include <reg_alloc.h>
#include <type_manager.h>

static u32 hash_func(const void *key) { return (usize)key; }
static int equal_func(const void *key1, const void *key2) {
    return (usize)key1 - (usize)key2;
}

void scc_reg_alloc_init(scc_reg_alloc_t *ctx, scc_reg_alloc_func_t strategy,
                        scc_ir_module_t *ir_module) {
    ctx->frame_alloc = nullptr;
    ctx->ir_module = ir_module;
    scc_hashtable_init(&ctx->node2loc, hash_func, equal_func);
    scc_vec_init(ctx->loc_vec);
    ctx->reg_alloc_func = strategy;
}

#define add_loc(ctx, loc, val_ref)                                             \
    do {                                                                       \
        scc_vec_push(ctx->loc_vec, loc);                                       \
        scc_hashtable_set(&ctx->node2loc, (void *)(usize)val_ref,              \
                          (void *)(usize)(scc_vec_size(ctx->loc_vec)));        \
    } while (0)

void scc_reg_alloc_strategy_pure_stack(scc_reg_alloc_t *ctx,
                                       scc_ir_func_t *func,
                                       scc_frame_alloc_ops_t *frame_alloc) {
    scc_reg_loc_t loc;

    // 为参数分配槽位（参数通过寄存器传入，但需要保存到栈上）
    scc_vec_foreach(func->params, i) {
        scc_ir_value_ref_t node_ref = scc_vec_at(func->params, i);
        loc.kind = SCC_REG_KIND_STACK_ADDR;
        loc.data.slot_idx =
            frame_alloc->alloc_spill_slot(frame_alloc, 8, 0); // 参数按8字节
        add_loc(ctx, loc, node_ref);
    }
    // 遍历所有指令，为需要存储结果的节点分配槽位
    scc_vec_foreach(func->bblocks, i) {
        scc_ir_bblock_ref_t bblock_ref = scc_vec_at(func->bblocks, i);
        scc_ir_bblock_t *bblock =
            scc_ir_module_get_bblock(ctx->ir_module, bblock_ref);
        scc_vec_foreach(bblock->instrs, j) {
            scc_ir_value_ref_t node_ref = scc_vec_at(bblock->instrs, j);
            scc_ir_value_t *node =
                scc_ir_module_get_value(ctx->ir_module, node_ref);
            if (node == nullptr)
                continue;
            switch (node->tag) {
            case SCC_IR_VALUE_TAG_LOAD:
            case SCC_IR_VALUE_TAG_OP:
            case SCC_IR_VALUE_TAG_GET_PTR:
            case SCC_IR_VALUE_TAG_GET_ELEM_PTR:
            case SCC_IR_VALUE_TAG_CALL: // 返回值
                loc.kind = SCC_REG_KIND_STACK;
                loc.data.slot_idx =
                    frame_alloc->alloc_spill_slot(frame_alloc, 8, 0);
                add_loc(ctx, loc, node_ref);
                break;
            case SCC_IR_VALUE_TAG_ALLOC: {
                scc_ir_type_t *type =
                    scc_ir_module_get_type(ctx->ir_module, node->type);
                Assert(type->tag == SCC_IR_TYPE_PTR);
                scc_ir_type_t *base_type = scc_ir_module_get_type(
                    ctx->ir_module, type->data.pointer.base);
                int size = scc_ir2mcode_type_width(ctx->ir_module, base_type);

                loc.kind = SCC_REG_KIND_STACK_ADDR;
                loc.data.slot_idx = frame_alloc->alloc_local_slot(
                    frame_alloc, size, 0, node->name);
                add_loc(ctx, loc, node_ref);
                break;
            }
            default:
                break;
            }
        }
    }
}
