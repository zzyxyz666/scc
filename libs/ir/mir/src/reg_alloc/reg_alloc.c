#include <core_pass/scc_reg_alloc.h>
#include <scc_hashtable.h>
#include <scc_mir_module.h>

// static void alloc_instr(scc_reg_alloc_ctx_t *ctx,
//                         scc_mir_instr_vec_t *instr_vec,
//                         scc_mir_instr_t *instr) {
//     const scc_reg_alloc_op_t *ops = &ctx->ops;
//     scc_mir_instr_vec_t before, after;
//     scc_vec_init(before);
//     scc_vec_init(after);

//     // 1. 标记隐式寄存器为占用
//     const int *implicit_uses, *implicit_defs;
//     ops->get_implicit_regs(ctx, instr->opcode, &implicit_uses,
//     &implicit_defs); for (const int *p = implicit_uses; *p != -1; p++)
//         ops->mark_reg_used(ctx, *p);
//     for (const int *p = implicit_defs; *p != -1; p++)
//         ops->mark_reg_used(ctx, *p);

//     SCC_VEC(int) preg_vec;
//     scc_vec_init(preg_vec);

//     for (int i = 0; i < instr->num_operands; i++) {
//         if (instr->operands[i].kind != SCC_MIR_OP_VREG)
//             continue;

//         int vreg = instr->operands[i].vreg;
//         scc_mir_vreg_op(ctx->func, vreg, &instr->operands[i]);

//         if (instr->operands[i].kind != SCC_MIR_OP_VREG)
//             continue;

//         // FIXME size alian
//         int slot = scc_mir_vreg_map2slot(ctx->func, vreg, 8, 8);
//         int preg = -1;
//         // if (implicit_uses && implicit_uses[0] != -1)
//         //     preg = implicit_uses[0];
//         // else
//         preg = ops->acquire_reg(ctx);
//         scc_vec_push(preg_vec, preg);

//         // 根据操作数读写属性决定是否需要 reload
//         scc_op_access_t acc = ops->get_operand_access(ctx, instr->opcode, i);
//         if (acc == SCC_REG_ALLOC_OP_ACCESS_READ ||
//             acc == SCC_REG_ALLOC_OP_ACCESS_READWRITE) {
//             ops->emit_reload(&before, preg, slot);
//         }

//         if (acc == SCC_REG_ALLOC_OP_ACCESS_WRITE ||
//             acc == SCC_REG_ALLOC_OP_ACCESS_READWRITE) {
//             ops->emit_spill(&after, preg, slot);
//         }

//         // 替换操作数为物理寄存器
//         instr->operands[i].kind = SCC_MIR_OP_PREG;
//         instr->operands[i].preg = preg;
//     }

//     scc_vec_foreach(preg_vec, i) {
//         int preg = scc_vec_at(preg_vec, i);
//         ops->release_reg(ctx, preg);
//     }

//     scc_vec_foreach(before, i) scc_vec_push(*instr_vec, scc_vec_at(before,
//     i)); scc_vec_push(*instr_vec, *instr); scc_vec_foreach(after, i)
//     scc_vec_push(*instr_vec, scc_vec_at(after, i));

//     // 7. 取消隐式寄存器的占用标记
//     Assert(ops->mark_reg_used != nullptr);
//     for (const int *p = implicit_defs; *p != -1; p++)
//         ops->mark_reg_used(ctx, *p);
//     for (const int *p = implicit_uses; *p != -1; p++)
//         ops->release_reg(ctx, *p);

//     scc_vec_free(before);
//     scc_vec_free(after);
// }

static void alloc_instr(scc_reg_alloc_ctx_t *ctx,
                        scc_mir_instr_vec_t *instr_vec,
                        scc_mir_instr_t *instr) {
    const scc_reg_alloc_op_t *ops = &ctx->ops;
    scc_mir_instr_vec_t before, after;
    scc_vec_init(before);
    scc_vec_init(after);

    // 隐式寄存器标记
    const int *implicit_uses, *implicit_defs;
    ops->get_implicit_regs(ctx, instr->opcode, &implicit_uses, &implicit_defs);
    for (const int *p = implicit_uses; *p != -1; p++)
        ops->mark_reg_used(ctx, *p);
    for (const int *p = implicit_defs; *p != -1; p++)
        ops->mark_reg_used(ctx, *p);

    // 指令内 vreg→preg 的简单映射（操作数不超过 8 个）
    int local_vreg[8], local_preg[8];
    int local_cnt = 0;

    SCC_VEC(int) allocated_pregs;
    scc_vec_init(allocated_pregs);

    for (int i = 0; i < instr->num_operands; i++) {
        scc_mir_operand_t *op = &instr->operands[i];

        // 只处理 vreg
        if (op->kind != SCC_MIR_OP_VREG)
            continue;

        int vreg = op->vreg;

        // 查询当前 vreg 的映射（可能已经被之前的分配改为 MEM 等，但我们只需要
        // slot）
        scc_mir_vreg_op(ctx->func, vreg, op);
        int slot;
        if (op->kind == SCC_MIR_OP_VREG) {
            // 还没有 slot → 分配一个
            slot = scc_mir_vreg_map2slot(ctx->func, vreg, 8, 8);
        } else {
            // 已经是 MEM，直接用它的 slot
            Assert(op->kind == SCC_MIR_OP_STACK_SLOT);
            slot = op->stack_slot;
        }

        // 在本指令内查找是否已为这个 vreg 分配了 preg
        int preg = -1;
        for (int k = 0; k < local_cnt; k++) {
            if (local_vreg[k] == vreg) {
                preg = local_preg[k];
                break;
            }
        }
        if (preg == -1) {
            // 新分配
            preg = ops->acquire_reg(ctx);
            scc_vec_push(allocated_pregs, preg);
            local_vreg[local_cnt] = vreg;
            local_preg[local_cnt] = preg;
            local_cnt++;
        }

        // 读写属性
        scc_op_access_t acc = ops->get_operand_access(ctx, instr->opcode, i);

        // reload: slot → preg
        if (acc == SCC_REG_ALLOC_OP_ACCESS_READ ||
            acc == SCC_REG_ALLOC_OP_ACCESS_READWRITE) {
            ops->emit_reload(&before, preg, slot);
        }

        // spill: preg → slot
        if (acc == SCC_REG_ALLOC_OP_ACCESS_WRITE ||
            acc == SCC_REG_ALLOC_OP_ACCESS_READWRITE) {
            ops->emit_spill(&after, preg, slot);
        }

        // 替换操作数
        op->kind = SCC_MIR_OP_PREG;
        op->preg = preg;
    }

    // 释放本指令分配的临时寄存器
    scc_vec_foreach(allocated_pregs, i)
        ops->release_reg(ctx, scc_vec_at(allocated_pregs, i));

    // 合并指令流
    scc_vec_foreach(before, i) scc_vec_push(*instr_vec, scc_vec_at(before, i));
    scc_vec_push(*instr_vec, *instr);
    scc_vec_foreach(after, i) scc_vec_push(*instr_vec, scc_vec_at(after, i));

    // 隐式寄存器清理
    for (const int *p = implicit_defs; *p != -1; p++)
        ops->mark_reg_used(ctx, *p);
    for (const int *p = implicit_uses; *p != -1; p++)
        ops->release_reg(ctx, *p);

    scc_vec_free(before);
    scc_vec_free(after);
    scc_vec_free(allocated_pregs);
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
            scc_mir_vreg_op(ctx->func, ins.operands[0].vreg, &ins.operands[0]);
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
    ctx->ops.clean_mark_regs(ctx);

    ctx->func = func;
    scc_vec_foreach(func->bblocks, i) {
        scc_cfg_bblock_id_t bb_id = scc_vec_at(func->bblocks, i);
        alloc_bb(ctx, module, bb_id);
    }
}

/* 公开入口 */
void scc_reg_alloc(scc_reg_alloc_ctx_t *ctx, scc_mir_module_t *module) {
    Assert(ctx != nullptr && module != nullptr);

    Assert(ctx->ops.acquire_reg != nullptr);
    Assert(ctx->ops.clean_mark_regs != nullptr);
    Assert(ctx->ops.emit_copy != nullptr);
    Assert(ctx->ops.emit_reload != nullptr);
    Assert(ctx->ops.emit_spill != nullptr);
    Assert(ctx->ops.get_implicit_regs != nullptr);
    Assert(ctx->ops.get_operand_access != nullptr);
    Assert(ctx->ops.mark_reg_used != nullptr);
    Assert(ctx->ops.release_reg != nullptr);

    scc_vec_foreach(module->cfg_module.funcs, i) {
        if (i == 0)
            continue;
        alloc_func(ctx, module, &scc_vec_at(module->cfg_module.funcs, i));
    }
}
