#include <core_pass/scc_reg_alloc.h>
#include <scc_mir_module.h>

static void alloc_instr(scc_reg_alloc_ctx_t *ctx,
                        scc_mir_instr_vec_t *instr_vec,
                        scc_mir_instr_t *instr) {
    const scc_reg_alloc_op_t *ops = &ctx->ops;
    usize instr_size = ctx->module->instr_size;
    if (ops->is_pseudo(instr)) {
        ops->handle_pseudo(ctx->func, (void *)instr, instr_vec);
        return;
    }

    scc_mir_instr_vec_t before, after;
    scc_vec_init(before);
    scc_vec_init(after);
    SCC_VEC(int) allocated;
    scc_vec_init(allocated);

    int opcode = ops->instr_opcode(instr);

    // 标记隐式寄存器
    const int *implicit_uses, *implicit_defs;
    ops->get_implicit_regs(ctx, opcode, &implicit_uses, &implicit_defs);
    for (const int *p = implicit_uses; *p != -1; p++)
        ops->mark_reg_used(ctx, *p);
    for (const int *p = implicit_defs; *p != -1; p++)
        ops->mark_reg_used(ctx, *p);

    int num_ops = ops->instr_num_operands(instr);
    for (int op_i = 0; op_i < num_ops; op_i++) {
        if (!ops->op_is_vreg(instr, op_i))
            continue;

        int vreg = ops->op_get_vreg(instr, op_i);
        int id = 0;
        int mapping = scc_mir_vreg_lookup(ctx->func, vreg, &id);
        int preg = id, slot = id;

        if (mapping == 1) {
            // 已预着色
            ops->mark_reg_used(ctx, preg);
            ops->op_set_preg(instr, op_i, preg);
            continue;
        }

        if (mapping == 0)
            slot = scc_mir_vreg_map2slot(ctx->func, vreg, 8, 8);

        preg = ops->acquire_reg(ctx);
        scc_vec_push(allocated, preg);

        scc_reg_op_access_t acc = ops->get_operand_access(ctx, opcode, op_i);
        if (acc == SCC_REG_ALLOC_OP_ACCESS_READ ||
            acc == SCC_REG_ALLOC_OP_ACCESS_READWRITE)
            ops->emit_reload(&before, preg, slot);
        if (acc == SCC_REG_ALLOC_OP_ACCESS_WRITE ||
            acc == SCC_REG_ALLOC_OP_ACCESS_READWRITE)
            ops->emit_spill(&after, preg, slot);

        ops->op_set_preg(instr, op_i, preg);
    }

    // 合并指令流
    scc_vec_foreach(before, i) scc_vec_sized_push(
        *instr_vec, instr_size, scc_vec_sized_at_ptr(before, instr_size, i),
        instr_size);
    scc_vec_sized_push(*instr_vec, instr_size, instr, instr_size);
    scc_vec_foreach(after, i) scc_vec_sized_push(
        *instr_vec, instr_size, scc_vec_sized_at_ptr(after, instr_size, i),
        instr_size);

    // 清理隐式寄存器
    for (const int *p = implicit_defs; *p != -1; p++)
        ops->mark_reg_used(ctx, *p);
    for (const int *p = implicit_uses; *p != -1; p++)
        ops->release_reg(ctx, *p);

    scc_vec_free(before);
    scc_vec_free(after);
    scc_vec_foreach(allocated, l)
        ops->release_reg(ctx, scc_vec_at(allocated, l));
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
