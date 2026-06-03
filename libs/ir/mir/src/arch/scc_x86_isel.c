#include <arch/scc_x86_isel.h>

#include <x86/scc_x86_iform.c>
#include <x86/scc_x86_reg.c>

static const char *preg_name(int preg_id) {
    if (preg_id < 1 || preg_id >= SCC_X86_REG_COUNT)
        return "???";
    return scc_x86_reg_table[preg_id].display_str;
}

static inline void scc_x86_dump_reg(scc_tree_dump_t *td,
                                    const scc_x86_reg_t reg) {
    if (scc_x86_reg_is_vreg(reg))
        scc_tree_dump_append_fmt(td, "%%%d", scc_x86_reg_get_vreg(reg));
    else
        scc_tree_dump_append_fmt(td, "$%s", preg_name(reg));
}

void scc_x86_instr_dump(scc_tree_dump_t *td, const scc_mir_func_t *func,
                        const scc_mir_x86_instr_t *instr) {
    if (instr->x86_instr.opcode >= SCC_X86_IFORM_COUNT ||
        instr->x86_instr.opcode < 0) {
        scc_tree_dump_append_fmt(td, "  ???");
        return;
    }
    scc_x86_iform_t opcode = instr->x86_instr.opcode;
    const scc_x86_iform_info_t *info = &scc_x86_iform_table[opcode];
    scc_tree_dump_append_fmt(td, "  %s", info->iform_name);
    for (int i = 0; i < instr->x86_instr.num_operands; i += 1) {
        if (i == 0)
            scc_tree_dump_append(td, " ");
        else
            scc_tree_dump_append_fmt(td, ", ");
        const scc_x86_operand_value_t *op = &instr->x86_instr.operands[i];
        switch (op->kind) {
        case SCC_X86_OPR_REG:
            scc_x86_dump_reg(td, op->reg);
            break;
        case SCC_X86_OPR_IMM:
            scc_tree_dump_append_fmt(td, "%ld", op->imm0);
            break;
        case SCC_X86_OPR_MEM:
            if (scc_x86_op_is_slot(op)) {
                int slot_id = scc_x86_op_slot_id(op);
                scc_mir_stack_slot_t *slot = scc_mir_unsafe_slot(func, slot_id);
                if (slot == nullptr) {
                    scc_tree_dump_append_fmt(td, "[slot:%d<null>]", slot_id);
                } else {
                    if (slot->arg_idx > 0) {
                        scc_tree_dump_append_fmt(td, "[slot:arg%d]",
                                                 slot->arg_idx);
                    } else {
                        scc_tree_dump_append_fmt(
                            td, "[slot:%d(of=%d,sz=%d,al=%d)]", slot_id,
                            slot->offset, slot->size, slot->alignment);
                    }
                }
            } else {
                scc_tree_dump_append(td, "(");
                scc_x86_dump_reg(td, op->mem.base);
                if (op->mem.index != SCC_X86_REG_INVALID) {
                    scc_tree_dump_append(td, "[");
                    scc_x86_dump_reg(td, op->mem.index);
                    scc_tree_dump_append(td, "]");
                }
                if (op->mem.scale != 1) {
                    scc_tree_dump_append_fmt(td, "(x%d)", op->mem.scale);
                }
                if (op->mem.disp.displacement != 0) {
                    i64 data = op->mem.disp.displacement < 0
                                   ? -op->mem.disp.displacement
                                   : op->mem.disp.displacement;
                    scc_tree_dump_append_fmt(
                        td, " %c %lld/%#llx",
                        op->mem.disp.displacement >= 0 ? '+' : '-', data, data);
                }
                scc_tree_dump_append(td, ")");
            }
            break;
        case SCC_X86_OPR_RELBR:
            scc_tree_dump_append(td, "<relbr>");
            break;
        case SCC_X86_OPR_RELOC:
            switch (op->reloc.target) {
            case SCC_X86_RELOC_TARGET_BBLOCK:
                scc_tree_dump_append_fmt(td, "<#BB%d>", op->reloc.bblock_id);
                break;
            case SCC_X86_RELOC_TARGET_SYMBOL:
                scc_tree_dump_append_fmt(td, "<%s>", op->reloc.global_name);
                break;
            default:
                scc_tree_dump_append_fmt(td, "<reloc>");
                break;
            }
            break;
        default:
            scc_tree_dump_append(td, "<?>");
            break;
        }
        scc_tree_dump_append_fmt(td, ".(%zu)", op->size_bits);
    }
}

// 将 LIR 值转换为 x86 操作数
scc_x86_operand_value_t scc_x86_lir_val_to_mir_op(scc_x86_64_isel_t *isel,
                                                  const scc_lir_val_t *val,
                                                  u8 size_bits) {
    scc_x86_operand_value_t op = {0};
    switch (val->kind) {
    case SCC_LIR_INSTR_KIND_NONE:
        op.kind = SCC_X86_OPR_NONE;
        break;
    case SCC_LIR_INSTR_KIND_VREG:
        op = scc_x86_op_vreg(val->data.reg, size_bits);
        int id = 0;
        int ret = scc_mir_vreg_lookup(isel->func, val->data.reg, &id);
        if (ret > 0) {
            op = scc_x86_op_preg(id, size_bits);
        } else if (ret < 0) {
            op = scc_x86_op_slot(id, size_bits);
        }
        break;
    case SCC_LIR_INSTR_KIND_IMM:
        op = scc_x86_op_imm(val->data.imm.data.digit, size_bits);
        break;
    case SCC_LIR_INSTR_KIND_FIMM:
        op = scc_x86_op_imm(*(i64 *)&val->data.fimm, size_bits);
        break;
    case SCC_LIR_INSTR_KIND_SYMBOL:
        op = scc_x86_op_reloc_global_relrip(val->data.symbol, 0);
        break;
    case SCC_LIR_INSTR_KIND_ARG:
        Assert(isel->abi_lowering.lower_param);
        isel->abi_lowering.lower_param(isel, val, &op);
        op.size_bits = size_bits;
        break;
    default:
        Panic("unsupported lir instr kind %d", val->kind);
        break;
    }
    return op;
}

// 虚拟临时寄存器分配（简单递增）
static scc_x86_operand_value_t new_vreg_temp(scc_x86_64_isel_t *isel,
                                             int size_bits) {
    return scc_x86_op_vreg(scc_mir_alloc_vreg(isel->func), size_bits);
}

/* 确保操作数为寄存器: IMM → 加载到临时虚拟寄存器 */
static scc_x86_operand_value_t ensure_reg(scc_x86_64_isel_t *isel,
                                          scc_x86_operand_value_t op) {
    if (op.kind == SCC_X86_OPR_IMM) {
        scc_x86_operand_value_t tmp = new_vreg_temp(isel, op.size_bits);
        scc_x86_emit_move(isel, tmp, op);
        return tmp;
    }
    return op;
}

static scc_x86_iform_t cond_to_setcc(scc_lir_cond_t cond) {
    switch (cond) {
    case SCC_LIR_COND_EQ:
        return SCC_X86_IFORM_SETZ_GPR8;
    case SCC_LIR_COND_NE:
        return SCC_X86_IFORM_SETNZ_GPR8;
    case SCC_LIR_COND_SLT:
        return SCC_X86_IFORM_SETL_GPR8;
    case SCC_LIR_COND_SLE:
        return SCC_X86_IFORM_SETLE_GPR8;
    case SCC_LIR_COND_SGT:
        return SCC_X86_IFORM_SETNLE_GPR8;
    case SCC_LIR_COND_SGE:
        return SCC_X86_IFORM_SETNL_GPR8;
    case SCC_LIR_COND_ULT:
        return SCC_X86_IFORM_SETB_GPR8;
    case SCC_LIR_COND_ULE:
        return SCC_X86_IFORM_SETBE_GPR8;
    case SCC_LIR_COND_UGT:
        return SCC_X86_IFORM_SETNBE_GPR8;
    case SCC_LIR_COND_UGE:
        return SCC_X86_IFORM_SETNB_GPR8;
    default:
        UNREACHABLE();
    }
}

static void emit_copy_if_needed(scc_x86_64_isel_t *isel,
                                scc_x86_operand_value_t dst,
                                scc_x86_operand_value_t src0) {
    if (scc_x86_op_is_vreg(&dst) && scc_x86_op_is_vreg(&src0) &&
        scc_x86_op_get_vreg(&dst) == scc_x86_op_get_vreg(&src0)) {
        return;
    }
    scc_x86_emit_move(isel, dst, src0);
}

static void emit_binary_op(scc_x86_64_isel_t *isel, scc_lir_op_t op,
                           scc_x86_operand_value_t dst,
                           scc_x86_operand_value_t src0,
                           scc_x86_operand_value_t src1) {
    emit_copy_if_needed(isel, dst, src0);

    Assert(src0.size_bits == src1.size_bits);
    // int is_8b = src0.size_bits == 8;
    int is_imm = src1.kind == SCC_X86_OPR_IMM;
    scc_x86_iform_t opcode;
    switch (op) {
    case SCC_LIR_ADD:
        opcode = is_imm ? SCC_X86_IFORM_ADD_GPRV_IMMZ
                        : SCC_X86_IFORM_ADD_GPRV_GPRV_03;
        break;
    case SCC_LIR_SUB:
        opcode = is_imm ? SCC_X86_IFORM_SUB_GPRV_IMMZ
                        : SCC_X86_IFORM_SUB_GPRV_GPRV_2B;
        break;
    case SCC_LIR_AND:
        opcode = is_imm ? SCC_X86_IFORM_AND_GPRV_IMMZ
                        : SCC_X86_IFORM_AND_GPRV_GPRV_23;
        break;
    case SCC_LIR_OR:
        opcode =
            is_imm ? SCC_X86_IFORM_OR_GPRV_IMMZ : SCC_X86_IFORM_OR_GPRV_GPRV_0B;
        break;
    case SCC_LIR_XOR:
        opcode = is_imm ? SCC_X86_IFORM_XOR_GPRV_IMMZ
                        : SCC_X86_IFORM_XOR_GPRV_GPRV_33;
        break;
    default:
        UNREACHABLE();
    }
    add_instr_2(isel, opcode, dst, src1);
}

void scc_x86_emit_move(scc_x86_64_isel_t *isel, scc_x86_operand_value_t dst_reg,
                       scc_x86_operand_value_t src) {
    scc_x86_emit_move_to_vec(&isel->instrs, dst_reg, src);
}

void scc_x86_emit_load(scc_x86_64_isel_t *isel, scc_x86_operand_value_t dst,
                       scc_x86_operand_value_t src) {
    scc_x86_operand_value_t tmp_reg = dst;
    if (dst.kind != SCC_X86_OPR_REG) {
        tmp_reg = new_vreg_temp(isel, src.size_bits);
    }
    scc_x86_emit_load_to_vec(&isel->instrs, tmp_reg, src);
    if (dst.kind != SCC_X86_OPR_REG) {
        scc_x86_emit_move(isel, dst, tmp_reg);
    }
}

void scc_x86_emit_store(scc_x86_64_isel_t *isel, scc_x86_operand_value_t dst,
                        scc_x86_operand_value_t src) {
    if (src.kind == SCC_X86_OPR_MEM) {
        scc_x86_operand_value_t tmp_reg = new_vreg_temp(isel, src.size_bits);
        scc_x86_emit_load(isel, tmp_reg, src);
        src = tmp_reg;
    }
    scc_x86_emit_store_to_vec(&isel->instrs, dst, src);
}

static void emit_load_addr(scc_x86_64_isel_t *isel, scc_x86_operand_value_t dst,
                           scc_x86_operand_value_t base,
                           scc_x86_operand_value_t index, int scale,
                           i64 offset) {
    usize size_bits = dst.size_bits;
    Assert(size_bits == 64);
    Assert(dst.kind == SCC_X86_OPR_REG);

    // ---- 处理 base ----
    scc_x86_operand_value_t base_reg = base;
    switch (base.kind) {
    case SCC_X86_OPR_REG:
        break;
    case SCC_X86_OPR_RELOC:
        Assert(base.reloc.target == SCC_X86_RELOC_TARGET_SYMBOL);
        base_reg = new_vreg_temp(isel, 64);
        scc_x86_emit_move(isel, base_reg, base);
        break;
    case SCC_X86_OPR_MEM:
        base_reg = new_vreg_temp(isel, 64);
        scc_x86_emit_move(isel, base_reg, base);
        break;
    default:
        Panic("Unsupported base kind %d in load_addr", base.kind);
    }

    // ---- 处理 index 和 scale ----
    // scale=0 表示 struct/union 字段 GEP：字段索引已被折叠进 offset，
    // x86-64 SIB 不支持 scale=0，所以跳 index register，直接用 base+disp
    scc_x86_reg_t index_reg = SCC_X86_REG_INVALID;
    int sib_scale = 1;
    if (scale != 0) {
        Assert(scale == 1 || scale == 2 || scale == 4 || scale == 8);
        sib_scale = scale;
        switch (index.kind) {
        case SCC_X86_OPR_REG:
            index_reg = index.reg;
            break;
        case SCC_X86_OPR_RELOC:
            Assert(index.reloc.target == SCC_X86_RELOC_TARGET_SYMBOL);
            index_reg = new_vreg_temp(isel, 64).reg;
            scc_x86_emit_move(isel, scc_x86_op_preg(index_reg, 64), index);
            break;
        case SCC_X86_OPR_MEM:
            index_reg = new_vreg_temp(isel, 64).reg;
            scc_x86_emit_move(isel, scc_x86_op_preg(index_reg, 64), index);
            break;
        case SCC_X86_OPR_IMM:
            index_reg = new_vreg_temp(isel, index.size_bits).reg;
            scc_x86_emit_move(isel, scc_x86_op_preg(index_reg, 64), index);
            break;
        default:
            Panic("Unsupported index kind %d in load_addr", index.kind);
        }
    }

    scc_x86_operand_value_t mem_op =
        scc_x86_op_mem((scc_x86_mem_t){.base = base_reg.reg,
                                       .index = index_reg,
                                       .scale = sib_scale,
                                       .disp.displacement = offset,
                                       .disp.displacement_bits = 8},
                       size_bits);
    scc_x86_emit_move(isel, dst, mem_op);
}

static void sel_mir(scc_x86_64_isel_t *isel, const scc_lir_instr_t *instr) {
    u8 size_bits = instr->size_bits;
    scc_x86_operand_value_t dst =
        scc_x86_lir_val_to_mir_op(isel, &instr->to, size_bits);
    scc_x86_operand_value_t src0 =
        scc_x86_lir_val_to_mir_op(isel, &instr->arg0, size_bits);
    scc_x86_operand_value_t src1 =
        scc_x86_lir_val_to_mir_op(isel, &instr->arg1, size_bits);

    switch (instr->op) {
        /* ---- 数据移动 ---- */
    case SCC_LIR_LOAD:
        // src0 是地址（可能是寄存器或内存操作数），dst 是寄存器
        scc_x86_emit_load(isel, dst, src0);
        break;
    case SCC_LIR_STORE:
        // src0 是要存储的值（寄存器），src1 是目标地址
        scc_x86_emit_store(isel, src1, src0);
        break;
    case SCC_LIR_MOV:
        // 纯粹的寄存器/立即数复制
        scc_x86_emit_move(isel, dst, src0);
        break;
    case SCC_LIR_LOAD_ADDR:
        // 计算地址，结果放入 dst（寄存器）
        emit_load_addr(isel, dst, src0, src1, instr->metadata.addr.scale,
                       instr->metadata.addr.offset);
        break;
    /* ---- 一元运算 ---- */
    case SCC_LIR_NEG:
        emit_copy_if_needed(isel, dst, src0);
        add_instr_1(isel, SCC_X86_IFORM_NEG_GPRV, dst);
        break;
    case SCC_LIR_NOT:
        emit_copy_if_needed(isel, dst, src0);
        add_instr_1(isel, SCC_X86_IFORM_NOT_GPRV, dst);
        break;
    /* ---- 算术/逻辑二元运算 ---- */
    case SCC_LIR_ADD:
    case SCC_LIR_SUB:
    case SCC_LIR_AND:
    case SCC_LIR_OR:
    case SCC_LIR_XOR:
        emit_binary_op(isel, instr->op, dst, src0, src1);
        break;

    case SCC_LIR_MUL:
        emit_copy_if_needed(isel, dst, src0);
        if (src1.kind == SCC_X86_OPR_IMM) {
            scc_x86_operand_value_t op = new_vreg_temp(isel, size_bits);
            scc_x86_emit_move(isel, op, src1);
            src1 = op;
        }
        add_instr_2(isel, SCC_X86_IFORM_IMUL_GPRV_GPRV, dst, src1);
        break;

    case SCC_LIR_SHL:
    case SCC_LIR_SHR:
    case SCC_LIR_SAR: {
        emit_copy_if_needed(isel, dst, src0);
        if (src1.kind == SCC_X86_OPR_IMM) {
            scc_x86_iform_t iform;
            switch (instr->op) {
            case SCC_LIR_SHL:
                iform = SCC_X86_IFORM_SHL_GPRV_IMMB_C1R4;
                break;
            case SCC_LIR_SHR:
                iform = SCC_X86_IFORM_SHR_GPRV_IMMB;
                break;
            case SCC_LIR_SAR:
                iform = SCC_X86_IFORM_SAR_GPRV_IMMB;
                break;
            default:
                UNREACHABLE();
            }
            add_instr_2(isel, iform, dst, src1);
        } else {
            scc_x86_operand_value_t cl = scc_x86_op_preg(SCC_X86_REG_CL, 8);
            scc_x86_emit_move(isel, cl, src1);
            scc_x86_iform_t iform;
            switch (instr->op) {
            case SCC_LIR_SHL:
                iform = SCC_X86_IFORM_SHL_GPRV_CL_D3R4;
                break;
            case SCC_LIR_SHR:
                iform = SCC_X86_IFORM_SHR_GPRV_CL;
                break;
            case SCC_LIR_SAR:
                iform = SCC_X86_IFORM_SAR_GPRV_CL;
                break;
            default:
                UNREACHABLE();
            }
            add_instr_2(isel, iform, dst, cl);
        }
    } break;

    /* ---- 除法与取模 ---- */
    case SCC_LIR_DIV_S:
    case SCC_LIR_DIV_U:
    case SCC_LIR_REM_S:
    case SCC_LIR_REM_U: {
        scc_x86_operand_value_t rax =
            scc_x86_op_preg(SCC_X86_REG_RAX, size_bits);
        scc_x86_operand_value_t rdx =
            scc_x86_op_preg(SCC_X86_REG_RDX, size_bits);

        if (instr->op == SCC_LIR_DIV_S || instr->op == SCC_LIR_REM_S) {
            if (size_bits < 64) {
                // TODO 可能需要在lir进行size对齐
                scc_x86_operand_value_t rax64 =
                    scc_x86_op_preg(SCC_X86_REG_RAX, 64);
                add_instr_2(isel, SCC_X86_IFORM_MOVSXD_GPRV_GPRZ, rax64, src0);
            } else {
                scc_x86_emit_move(isel, rax, src0);
            }
            add_instr_0(isel, SCC_X86_IFORM_CQO);
        } else {
            scc_x86_emit_move(isel, rax, src0);
            scc_x86_operand_value_t zero = scc_x86_op_imm(0, size_bits);
            scc_x86_emit_move(isel, rdx, zero);
        }

        scc_x86_iform_t div_if =
            (instr->op == SCC_LIR_DIV_S || instr->op == SCC_LIR_REM_S)
                ? SCC_X86_IFORM_IDIV_GPRV
                : SCC_X86_IFORM_DIV_GPRV;
        scc_x86_operand_value_t divisor = src1;
        if (src1.kind == SCC_X86_OPR_IMM) {
            divisor = new_vreg_temp(isel, size_bits);
            scc_x86_emit_move(isel, divisor, src1);
        }
        add_instr_1(isel, div_if, divisor);

        if (instr->op == SCC_LIR_REM_S || instr->op == SCC_LIR_REM_U)
            scc_x86_emit_move(isel, dst, rdx);
        else
            scc_x86_emit_move(isel, dst, rax);
    } break;

    /* ---- 比较指令 ---- */
    case SCC_LIR_CMP: {
        Assert(src0.size_bits == src1.size_bits);
        if (src0.kind == SCC_X86_OPR_IMM) {
            scc_x86_operand_value_t tmp_reg =
                new_vreg_temp(isel, src0.size_bits);
            scc_x86_emit_move(isel, tmp_reg, src0);
            src0 = tmp_reg;
        }
        if (scc_x86_op_is_vreg(&src0) && src1.kind == SCC_X86_OPR_IMM)
            // SCC_X86_IFORM_CMP_GPR8_IMMB_82R7 历史遗留指令在amd64中已不再使用
            add_instr_2(isel,
                        src0.size_bits == 8 ? SCC_X86_IFORM_CMP_GPR8_IMMB_80R7
                                            : SCC_X86_IFORM_CMP_GPRV_IMMZ,
                        src0, src1);
        else if (scc_x86_op_is_vreg(&src0) && scc_x86_op_is_vreg(&src1))
            add_instr_2(isel,
                        src0.size_bits == 8 ? SCC_X86_IFORM_CMP_GPR8_GPR8_3A
                                            : SCC_X86_IFORM_CMP_GPRV_GPRV_3B,
                        src0, src1);
        else
            UNREACHABLE();

        scc_x86_iform_t setcc = cond_to_setcc(instr->metadata.cond);
        add_instr_1(isel, setcc, dst);
        if (size_bits > 8) {
            scc_x86_operand_value_t one = scc_x86_op_imm(1, size_bits);
            add_instr_2(isel,
                        src1.size_bits == 8 ? SCC_X86_IFORM_AND_GPR8_IMMB_82R4
                                            : SCC_X86_IFORM_AND_GPRV_IMMZ,
                        dst, one);
        }
    } break;

    /* ---- 条件分支 ---- */
    case SCC_LIR_BR: {
        scc_x86_operand_value_t true_bb =
            scc_x86_op_reloc_block(instr->metadata.br.true_target, 0);
        scc_x86_operand_value_t false_bb =
            scc_x86_op_reloc_block(instr->metadata.br.false_target, 0);
        true_bb.size_bits = instr->size_bits;
        false_bb.size_bits = instr->size_bits;
        add_instr_2(isel,
                    src0.size_bits == 8 ? SCC_X86_IFORM_TEST_GPR8_GPR8
                                        : SCC_X86_IFORM_TEST_GPRV_GPRV,
                    src0, src0);
        add_instr_1(isel, SCC_X86_IFORM_JNZ_RELBRZ, true_bb);
        add_instr_1(isel, SCC_X86_IFORM_JMP_RELBRZ, false_bb);
    } break;

    case SCC_LIR_JMP: {
        scc_x86_operand_value_t jmp_bb =
            scc_x86_op_reloc_block(instr->metadata.jmp_target, 0);
        add_instr_1(isel, SCC_X86_IFORM_JMP_RELBRZ, jmp_bb);
    } break;

    /* ---- 栈分配 ---- */
    case SCC_LIR_ALLOCA: {
        scc_x86_operand_value_t op =
            scc_x86_lir_val_to_mir_op(isel, &instr->to, instr->size_bits);
        scc_mir_x86_instr_t x86instr;
        x86instr.instr.opcode = SCC_MIR_PSEUDO_ALLOCA;
        Assert(op.kind == SCC_X86_OPR_REG);
        x86instr.instr.data.alloc.vreg = op.reg;
        x86instr.instr.data.alloc.size_bits = instr->metadata.alloca.size_bits;
        x86instr.instr.data.alloc.align_bits =
            instr->metadata.alloca.align_bits;
        scc_vec_push(isel->instrs, x86instr);
        scc_mir_vreg_map2slot(isel->func, instr->to.data.reg,
                              instr->metadata.alloca.size_bits,
                              instr->metadata.alloca.align_bits
                                  ? instr->metadata.alloca.align_bits
                                  : 8);
        break;
    }

    /* ---- 类型扩展 ---- */
    case SCC_LIR_EXTEND: {
        int from_size_bits = instr->metadata.extend.from_size_bits;
        scc_x86_operand_value_t ext_src =
            scc_x86_lir_val_to_mir_op(isel, &instr->arg0, from_size_bits);
        ext_src = ensure_reg(isel, ext_src);

        if (instr->ext == SCC_LIR_EXT_ZEXT) {
            if (from_size_bits == 32) {
                // 32→64: x86-64 写32位寄存器自动零扩展到64位
                scc_x86_emit_move(isel, dst, ext_src);
            } else {
                scc_x86_iform_t iform = (from_size_bits == 8)
                                            ? SCC_X86_IFORM_MOVZX_GPRV_GPR8
                                            : SCC_X86_IFORM_MOVZX_GPRV_GPR16;
                add_instr_2(isel, iform, dst, ext_src);
            }
        } else if (instr->ext == SCC_LIR_EXT_SEXT) {
            scc_x86_iform_t iform;
            switch (from_size_bits) {
            case 8:
                iform = SCC_X86_IFORM_MOVSX_GPRV_GPR8;
                break;
            case 16:
                iform = SCC_X86_IFORM_MOVSX_GPRV_GPR16;
                break;
            case 32:
                iform = SCC_X86_IFORM_MOVSXD_GPRV_GPRZ;
                break;
            default:
                UNREACHABLE();
            }
            add_instr_2(isel, iform, dst, ext_src);
        } else {
            UNREACHABLE();
        }
        break;
    }

    /* ---- 其他（占位） ---- */
    case SCC_LIR_NOP:
        add_instr_0(isel, SCC_X86_IFORM_NOP_90);
        break;

    /* ---- 调用与返回 ---- */
    case SCC_LIR_CALL: {
        Assert(isel->abi_lowering.lower_call);
        isel->abi_lowering.lower_call(isel, instr);
    } break;
    case SCC_LIR_CALL_INDIRECT: {
        Assert(isel->abi_lowering.lower_call);
        isel->abi_lowering.lower_call(isel, instr);
    } break;
    case SCC_LIR_RET: {
        Assert(isel->abi_lowering.lower_ret);
        isel->abi_lowering.lower_ret(isel, instr);
    } break;

    case SCC_LIR_MEMCPY: {
        scc_lir_val_t dest_val = instr->metadata.memcpy.dest;
        scc_lir_val_t src_val = instr->metadata.memcpy.src;

        // 将 dest 的地址放入 RDI
        scc_x86_operand_value_t dest_op =
            scc_x86_lir_val_to_mir_op(isel, &dest_val, 64);
        scc_x86_emit_move(isel, scc_x86_op_preg(SCC_X86_REG_RDI, 64), dest_op);

        // 将 src 的地址放入 RSI
        scc_x86_operand_value_t src_op =
            scc_x86_lir_val_to_mir_op(isel, &src_val, 64);
        scc_x86_emit_move(isel, scc_x86_op_preg(SCC_X86_REG_RSI, 64), src_op);

        // 长度处理保持不变...
        scc_x86_operand_value_t len_op =
            scc_x86_lir_val_to_mir_op(isel, &instr->metadata.memcpy.size, 64);
        scc_x86_emit_move(isel, scc_x86_op_preg(SCC_X86_REG_RCX, 64), len_op);

        add_instr_0(isel, SCC_X86_IFORM_REP_MOVSB);
    } break;
    default: {
        Panic("unsupported instruction %d", instr->op);
    } break;
    }
}

static void sel_func(const scc_lir_module_t *lir_module,
                     const scc_lir_func_t *func, scc_x86_64_isel_t *isel) {
    scc_vec_foreach(func->bblocks, i) {
        scc_vec_init(isel->instrs);

        scc_cfg_bblock_id_t id = scc_vec_at(func->bblocks, i);
        scc_cfg_bblock_t *bb =
            scc_cfg_module_unsafe_get_bblock(&lir_module->cfg_module, id);
        scc_lir_instr_vec_t *instrs = SCC_LIR_BBLOCK_VALUES(bb);
        scc_vec_foreach(*instrs, i) {
            scc_lir_instr_t *ins = &scc_vec_at(*instrs, i);
            // HACK BR size_bits
            if (ins->op == SCC_LIR_BR) {
                ins->size_bits = scc_vec_at(*instrs, i - 1).size_bits;
            }
            sel_mir(isel, ins);
        }

        bb->values = *(scc_cfg_value_vec_t *)&isel->instrs;
        scc_vec_init(isel->instrs);
    }
}

void scc_isel_x86_64(scc_mir_module_t *mir_module,
                     const scc_lir_module_t *lir_module,
                     scc_x86_64_isel_t *isel) {

    mir_module->instr_size = sizeof(scc_mir_x86_instr_t);
    scc_vec_foreach(lir_module->cfg_module.funcs, i) {
        if (i == 0)
            continue;
        scc_lir_func_t *func = &scc_vec_at(lir_module->cfg_module.funcs, i);

        scc_mir_func_meta_t *func_meta =
            scc_malloc(sizeof(scc_mir_func_meta_t));
        Assert(func_meta != nullptr);
        scc_mir_func_meta_init(func_meta);
        func_meta->vregs_count = SCC_LIR_FUNC_META(func)->vregs_count;
        func_meta->need_va_args = SCC_LIR_FUNC_META(func)->is_va_arg;
        func->meta = func_meta;

        isel->func = func;
        scc_vec_push(mir_module->func_metas, func_meta);
        sel_func(lir_module, func, isel);
    }
}
