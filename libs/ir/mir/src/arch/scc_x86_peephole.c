#include <arch/scc_x86_mir.h>
#include <scc_mir_module.h>

static bool same_x86_operand(const scc_x86_operand_value_t *a,
                             const scc_x86_operand_value_t *b) {
    if (a->kind != b->kind)
        return false;
    switch (a->kind) {
    case SCC_X86_OPR_REG:
        return a->reg == b->reg;
    case SCC_X86_OPR_MEM:
        return a->mem.base == b->mem.base && a->mem.index == b->mem.index &&
               a->mem.scale == b->mem.scale &&
               a->mem.disp.displacement == b->mem.disp.displacement;
    case SCC_X86_OPR_IMM:
        return a->imm0 == b->imm0;
    default:
        return false;
    }
}

static bool is_store_to_mem(const scc_mir_x86_instr_t *ins) {
    int op = ins->x86_instr.opcode;
    return op == SCC_X86_IFORM_MOV_MEMV_GPRV ||
           op == SCC_X86_IFORM_MOV_MEMV_IMMZ;
}

static bool is_load_from_mem(const scc_mir_x86_instr_t *ins) {
    int op = ins->x86_instr.opcode;
    return op == SCC_X86_IFORM_MOV_GPRV_MEMV;
}

static bool is_reg_reg_move(const scc_mir_x86_instr_t *ins) {
    int op = ins->x86_instr.opcode;
    return op == SCC_X86_IFORM_MOV_GPRV_GPRV_8B;
}

void scc_x86_peephole_optimize(scc_mir_module_t *module) {
    Assert(module != nullptr);
    usize instr_size = module->instr_size;

    // 遍历函数
    scc_vec_foreach(module->cfg_module.funcs, i) {
        if (i == 0)
            continue;
        scc_mir_func_t *func = &scc_vec_at(module->cfg_module.funcs, i);

        // 遍历基本块
        scc_vec_foreach(func->bblocks, j) {
            scc_cfg_bblock_id_t bb_id = scc_vec_at(func->bblocks, j);
            scc_cfg_bblock_t *bb =
                scc_cfg_module_unsafe_get_bblock(&module->cfg_module, bb_id);
            Assert(bb != nullptr);

            scc_mir_instr_vec_t *old_vec = SCC_MIR_BBLOCK_VALUES_PTR(bb);
            if (scc_vec_size(*old_vec) == 0)
                continue;

            size_t old_count = scc_vec_size(*old_vec);
            // 构建新向量
            scc_mir_instr_vec_t new_vec;
            scc_vec_init(new_vec);

            for (size_t k = 0; k < old_count;) {
                if (k + 1 >= old_count) {
                    // 剩余不足2条，直接复制
                    void *ins_ptr =
                        scc_vec_sized_at_ptr(*old_vec, instr_size, k);
                    scc_vec_sized_push(new_vec, instr_size, ins_ptr,
                                       instr_size);
                    k++;
                    continue;
                }

                scc_mir_x86_instr_t *i0 =
                    (scc_mir_x86_instr_t *)scc_vec_sized_at_ptr(*old_vec,
                                                                instr_size, k);
                scc_mir_x86_instr_t *i1 =
                    (scc_mir_x86_instr_t *)scc_vec_sized_at_ptr(
                        *old_vec, instr_size, k + 1);

                int op0 = i0->x86_instr.opcode;
                int op1 = i1->x86_instr.opcode;

                // 模式 A: store reg, mem 后紧跟 load mem, reg (同一 reg 和 mem)
                if (is_store_to_mem(i0) && is_load_from_mem(i1) &&
                    i0->x86_instr.num_operands >= 2 &&
                    i1->x86_instr.num_operands >= 2) {
                    scc_x86_operand_value_t *store_dst =
                        &i0->x86_instr.operands[0]; // mem
                    scc_x86_operand_value_t *store_src =
                        &i0->x86_instr.operands[1]; // reg/imm
                    scc_x86_operand_value_t *load_dst =
                        &i1->x86_instr.operands[0]; // reg
                    scc_x86_operand_value_t *load_src =
                        &i1->x86_instr.operands[1]; // mem

                    if (store_src->kind == SCC_X86_OPR_REG &&
                        load_dst->kind == SCC_X86_OPR_REG &&
                        same_x86_operand(store_dst, load_src) &&
                        store_src->reg == load_dst->reg) {
                        // 两条指令相互抵消，都跳过
                        k += 2;
                        continue;
                    }
                }

                // 模式 B: load mem, reg 后紧跟 store reg, mem (同一 reg 和 mem)
                if (is_load_from_mem(i0) && is_store_to_mem(i1) &&
                    i0->x86_instr.num_operands >= 2 &&
                    i1->x86_instr.num_operands >= 2) {
                    scc_x86_operand_value_t *load_dst =
                        &i0->x86_instr.operands[0]; // reg
                    scc_x86_operand_value_t *load_src =
                        &i0->x86_instr.operands[1]; // mem
                    scc_x86_operand_value_t *store_dst =
                        &i1->x86_instr.operands[0]; // mem
                    scc_x86_operand_value_t *store_src =
                        &i1->x86_instr.operands[1]; // reg

                    if (store_src->kind == SCC_X86_OPR_REG &&
                        load_dst->kind == SCC_X86_OPR_REG &&
                        same_x86_operand(load_src, store_dst) &&
                        load_dst->reg == store_src->reg) {
                        k += 2;
                        continue;
                    }
                }

                // 模式 C: mov r1, r2 后跟 mov r2, r1
                if (is_reg_reg_move(i0) && is_reg_reg_move(i1) &&
                    i0->x86_instr.num_operands >= 2 &&
                    i1->x86_instr.num_operands >= 2) {
                    scc_x86_operand_value_t *dst0 = &i0->x86_instr.operands[0];
                    scc_x86_operand_value_t *src0 = &i0->x86_instr.operands[1];
                    scc_x86_operand_value_t *dst1 = &i1->x86_instr.operands[0];
                    scc_x86_operand_value_t *src1 = &i1->x86_instr.operands[1];

                    if (dst0->kind == SCC_X86_OPR_REG &&
                        src0->kind == SCC_X86_OPR_REG &&
                        dst1->kind == SCC_X86_OPR_REG &&
                        src1->kind == SCC_X86_OPR_REG &&
                        dst0->reg == src1->reg && src0->reg == dst1->reg) {
                        // 保留第一条，删除第二条
                        scc_vec_sized_push(new_vec, instr_size, i0, instr_size);
                        k += 2;
                        continue;
                    }
                }

                // 未匹配，保留当前指令
                scc_vec_sized_push(new_vec, instr_size, i0, instr_size);
                k++;
            }

            // 替换基本块的指令向量
            scc_vec_free(*old_vec);
            *old_vec = new_vec;
        }
    }
}
