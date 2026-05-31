#include <core_pass/scc_reg_alloc.h>
#include <scc_mir_module.h>

static void alloc_instr(scc_reg_alloc_ctx_t *ctx,
                        scc_mir_instr_vec_t *instr_vec,
                        scc_mir_instr_t *instr) {
    const scc_reg_alloc_op_t *ops = &ctx->ops;
    usize instr_size = ctx->module->instr_size;

    if (instr->opcode < 0) {
        if (instr->opcode != SCC_MIR_PSEUDO_ALLOCA) {
            scc_vec_sized_push(*instr_vec, instr_size, instr, instr_size);
        }
        return;
    }

    scc_mir_instr_vec_t before, after;
    scc_vec_init(before);
    scc_vec_init(after);
    SCC_VEC(int) allocated;
    scc_vec_init(allocated);

    // 获取隐式寄存器
    const int *implicit_uses, *implicit_defs;
    ops->get_implicit_regs(ctx, instr->opcode, &implicit_uses, &implicit_defs);
    for (const int *p = implicit_uses; *p != -1; p++)
        ops->mark_reg_used(ctx, *p);
    for (const int *p = implicit_defs; *p != -1; p++)
        ops->mark_reg_used(ctx, *p);

    // 初始化迭代器
    scc_reg_alloc_iter_t iter;
    iter.instr = instr;
    ops->alloc_iter_begin(&iter);

    int vreg;
    int size;
    scc_reg_op_access_t access;
    while (ops->alloc_iter_next(&iter, &vreg, &size, &access)) {
        int id = 0;
        int mapping = scc_mir_vreg_lookup(ctx->func, vreg, &id);
        int preg = id, slot = id;

        if (mapping == 1) {
            ops->mark_reg_used(ctx, preg);
            ops->alloc_iter_replace_preg(&iter, preg, size);
            continue;
        }
        if (mapping == 0)
            slot = scc_mir_vreg_map2slot(ctx->func, vreg, size, 8);
        preg = ops->acquire_reg(ctx);
        if (preg >= 0) {
            scc_vec_push(allocated, preg);

            if (access == SCC_REG_ALLOC_OP_ACCESS_READ ||
                access == SCC_REG_ALLOC_OP_ACCESS_READWRITE)
                ops->emit_reload(&before, preg, slot, size);
            if (access == SCC_REG_ALLOC_OP_ACCESS_WRITE ||
                access == SCC_REG_ALLOC_OP_ACCESS_READWRITE)
                ops->emit_spill(&after, preg, slot, size);

            ops->alloc_iter_replace_preg(&iter, preg, size);
        } else {
            /* 寄存器耗尽（顺序策略）：vreg 直接使用栈槽 */
            ops->alloc_iter_replace_slot(&iter, slot, size);
        }
    }
    ops->alloc_iter_end(&iter);

    // 合并 before / instr / after
    for (size_t i = 0; i < scc_vec_size(before); i++) {
        void *p = scc_vec_sized_at_ptr(before, instr_size, i);
        scc_vec_sized_push(*instr_vec, instr_size, p, instr_size);
    }
    scc_vec_sized_push(*instr_vec, instr_size, instr, instr_size);
    for (size_t i = 0; i < scc_vec_size(after); i++) {
        void *p = scc_vec_sized_at_ptr(after, instr_size, i);
        scc_vec_sized_push(*instr_vec, instr_size, p, instr_size);
    }

    // 释放隐式寄存器
    for (const int *p = implicit_defs; *p != -1; p++)
        ops->release_reg(ctx, *p);
    for (const int *p = implicit_uses; *p != -1; p++)
        ops->release_reg(ctx, *p);

    scc_vec_free(before);
    scc_vec_free(after);
    for (size_t i = 0; i < scc_vec_size(allocated); i++)
        ops->release_reg(ctx, scc_vec_at(allocated, i));
    scc_vec_free(allocated);
}

void scc_reg_alloc(scc_reg_alloc_ctx_t *ctx, scc_mir_module_t *module) {
    const scc_reg_alloc_op_t *ops = &ctx->ops;
    ctx->module = module;

    scc_vec_foreach(module->cfg_module.funcs, i) {
        if (i == 0)
            continue;
        scc_mir_func_t *func = &scc_vec_at(module->cfg_module.funcs, i);

        ops->clean_mark_regs(ctx);
        ctx->func = func;

        scc_vec_foreach(func->bblocks, j) {
            scc_cfg_bblock_id_t bb_id = scc_vec_at(func->bblocks, j);
            scc_cfg_bblock_t *bb =
                scc_cfg_module_unsafe_get_bblock(&module->cfg_module, bb_id);
            scc_mir_instr_vec_t *old_instrs = SCC_MIR_BBLOCK_VALUES_PTR(bb);
            scc_mir_instr_vec_t new_instrs;
            scc_vec_init(new_instrs);

            scc_vec_foreach(*old_instrs, k) {
                scc_mir_instr_t *instr = scc_vec_sized_at_ptr(
                    *old_instrs, ctx->module->instr_size, k);
                alloc_instr(ctx, &new_instrs, instr);
            }

            scc_vec_free(*old_instrs);
            *old_instrs = new_instrs;
        }
    }
}