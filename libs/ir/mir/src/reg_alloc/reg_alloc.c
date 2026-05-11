#include <core_pass/scc_reg_alloc.h>
#include <scc_hashtable.h>
#include <scc_mir_module.h>

static int ensure_slot(scc_reg_alloc_ctx_t *ctx, int vreg) {
    void *key = (void *)(usize)vreg;
    void *val = scc_hashtable_get(&ctx->func_meta->vreg2slot, key);
    if (val != NULL)
        return (int)(usize)val;
    int new_slot = scc_vec_size(ctx->func_meta->stack_slots) + 1; // 1-based
    scc_mir_stack_slot_t s = {
        .slot_id = new_slot, .size = 8, .alignment = 8, .offset = 0};
    scc_vec_push(ctx->func_meta->stack_slots, s);
    scc_hashtable_set(&ctx->func_meta->vreg2slot, key, (void *)(usize)new_slot);
    return new_slot;
}

static void alloc_instr(scc_reg_alloc_ctx_t *ctx,
                        scc_mir_instr_vec_t *instr_vec,
                        scc_mir_instr_t *instr) {
    const scc_reg_alloc_op_t *ops = ctx->ops;
    scc_mir_instr_vec_t before_instrs;
    scc_vec_init(before_instrs);
    scc_mir_instr_vec_t after_instrs;
    scc_vec_init(after_instrs);

    for (int i = 0; i < instr->num_operands; i += 1) {
        if (instr->operands[i].kind != SCC_MIR_OP_VREG) {
            continue;
        }

        int vreg = instr->operands[i].vreg;
        scc_op_access_t op_access =
            ops->get_operand_access(ctx, instr->opcode, i);
        int slot = ensure_slot(ctx, vreg);

        int preg = -1;
        // if (implicit_uses && implicit_uses[0] != -1)
        //     preg = implicit_uses[0];
        // else
        preg = ops->acquire_reg(ctx);

        if (op_access == SCC_REG_ALLOC_OP_ACCESS_READ ||
            op_access == SCC_REG_ALLOC_OP_ACCESS_READWRITE) {
            ops->emit_reload(&before_instrs, preg, slot);
        }
        instr->operands[i].kind = SCC_MIR_OP_PREG;
        instr->operands[i].preg = preg;
        if (op_access == SCC_REG_ALLOC_OP_ACCESS_WRITE ||
            op_access == SCC_REG_ALLOC_OP_ACCESS_READWRITE) {
            ops->emit_spill(&after_instrs, preg, slot);
        }

        ops->release_reg(ctx, preg);
    }

    scc_vec_foreach(before_instrs, i) {
        scc_vec_push(*instr_vec, scc_vec_at(before_instrs, i));
    }
    scc_vec_push(*instr_vec, *instr);
    // TODO reverse it
    scc_vec_foreach(after_instrs, i) {
        scc_vec_push(*instr_vec, scc_vec_at(after_instrs, i));
    }
}

/* 对一个基本块执行分配 */
static void alloc_bb(scc_reg_alloc_ctx_t *ctx, scc_mir_module_t *module,
                     scc_cfg_bblock_id_t bb_id) {
    scc_cfg_bblock_t *bb =
        scc_cfg_module_unsafe_get_bblock(&module->cfg_module, bb_id);
    Assert(bb != nullptr);
    scc_mir_instr_vec_t *old_instrs = SCC_MIR_BBLOCK_VALUES(bb);

    scc_mir_instr_vec_t new_instrs;
    scc_vec_init(new_instrs);

    scc_vec_foreach(*old_instrs, i) {
        scc_mir_instr_t ins = scc_vec_at(*old_instrs, i);
        if (ins.opcode == SCC_MIR_PSUEDO_ALLOCA) {
            scc_vec_push(new_instrs, ins);
            continue;
        }
        alloc_instr(ctx, &new_instrs, &ins);
    }

    scc_vec_free(*old_instrs);
    *old_instrs = new_instrs;
}

/* 对一个函数运行分配 */
static void alloc_func(scc_reg_alloc_ctx_t *ctx, scc_mir_module_t *module,
                       scc_mir_func_t *func) {

    ctx->func_meta = SCC_MIR_FUNC_META(func);
    scc_vec_foreach(func->bblocks, i) {
        scc_cfg_bblock_id_t bb_id = scc_vec_at(func->bblocks, i);
        alloc_bb(ctx, module, bb_id);
    }
    ctx->func_meta = nullptr;
}

/* 公开入口 */
void scc_reg_alloc(scc_reg_alloc_ctx_t *ctx, scc_mir_module_t *module) {
    Assert(ctx != nullptr && module != nullptr);
    scc_vec_foreach(module->cfg_module.funcs, i) {
        if (i == 0)
            continue;
        alloc_func(ctx, module, &scc_vec_at(module->cfg_module.funcs, i));
    }
}
