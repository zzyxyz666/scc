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
    scc_x86_iform_t iform = instr->x86_instr.opcode;
    const scc_x86_iform_info_t *info = &scc_x86_iform_table[iform];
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
                    scc_tree_dump_append_fmt(td, "[slot:%d(of=%d,sz=%d,al=%d)]",
                                             slot_id, slot->offset, slot->size,
                                             slot->alignment);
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
                    scc_tree_dump_append_fmt(
                        td, " %c %llu",
                        op->mem.disp.displacement >= 0 ? '+' : '-',
                        op->mem.disp.displacement < 0
                            ? -op->mem.disp.displacement
                            : op->mem.disp.displacement);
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
        scc_tree_dump_append_fmt(td, "(%zu)", op->size);
    }
}

// 将 LIR 值转换为 x86 操作数
scc_x86_operand_value_t scc_x86_lir_val_to_mir_op(scc_x86_64_isel_t *isel,
                                                  const scc_lir_val_t *val) {
    scc_x86_operand_value_t op = {0};
    switch (val->kind) {
    case SCC_LIR_INSTR_KIND_NONE:
        op.kind = SCC_X86_OPR_NONE;
        break;
    case SCC_LIR_INSTR_KIND_VREG:
        op = scc_x86_op_vreg(val->data.reg);
        int id = 0;
        int ret = scc_mir_vreg_lookup(isel->func, val->data.reg, &id);
        if (ret > 0) {
            op = scc_x86_op_preg(id);
        } else if (ret < 0) {
            op = scc_x86_op_slot(id);
        }
        break;
    case SCC_LIR_INSTR_KIND_IMM:
        op = scc_x86_op_imm(val->data.imm.data.digit);
        break;
    case SCC_LIR_INSTR_KIND_FIMM:
        op = scc_x86_op_imm(*(i64 *)&val->data.fimm);
        break;
    case SCC_LIR_INSTR_KIND_SYMBOL:
        op = scc_x86_op_reloc_global_relrip(val->data.symbol, 0);
        break;
    case SCC_LIR_INSTR_KIND_ARG:
        Assert(isel->abi_lowering.lower_param);
        isel->abi_lowering.lower_param(isel, val, &op);
        break;
    default:
        Panic("unsupported lir instr kind %d", val->kind);
        break;
    }
    return op;
}

static scc_x86_operand_value_t build_mem_op(scc_x86_64_isel_t *isel,
                                            scc_x86_operand_value_t base,
                                            scc_x86_operand_value_t index,
                                            int scale, i64 offset) {
    (void)isel;
    scc_x86_operand_value_t mem_op;
    mem_op.kind = SCC_X86_OPR_MEM;
    // base 必须为寄存器
    Assert(base.kind == SCC_X86_OPR_REG);
    mem_op.mem.base = base.reg;
    // index 可选
    if (index.kind == SCC_X86_OPR_REG) {
        mem_op.mem.index = index.reg;
        mem_op.mem.scale = scale;
    } else {
        mem_op.mem.index = SCC_X86_REG_INVALID;
        mem_op.mem.scale = 1;
    }
    mem_op.mem.disp.displacement = offset;
    mem_op.mem.disp.displacement_bits = 0;
    return mem_op;
}

// 虚拟临时寄存器分配（简单递增）
static scc_x86_operand_value_t new_vreg_temp(scc_x86_64_isel_t *isel) {
    return scc_x86_op_vreg(scc_mir_alloc_vreg(isel->func));
}

static void emit_compare(scc_x86_64_isel_t *isel, scc_x86_operand_value_t op0,
                         scc_x86_operand_value_t op1, u8 size) {
    (void)size;
    if (scc_x86_op_is_vreg(&op0) && op1.kind == SCC_X86_OPR_IMM) {
        add_instr_2(isel, SCC_X86_IFORM_CMP_GPRV_IMMZ, op0, op1, size);
    } else if (scc_x86_op_is_vreg(&op0) && scc_x86_op_is_vreg(&op1)) {
        add_instr_2(isel, SCC_X86_IFORM_CMP_GPRV_GPRV_3B, op0, op1, size);
    } else {
        UNREACHABLE();
    }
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
                                scc_x86_operand_value_t src0, u8 size) {
    if (scc_x86_op_is_vreg(&dst) && scc_x86_op_is_vreg(&src0) &&
        scc_x86_op_get_vreg(&dst) == scc_x86_op_get_vreg(&src0)) {
        return;
    }
    scc_x86_emit_move(isel, dst, src0, size);
}

static void emit_binary_op(scc_x86_64_isel_t *isel, scc_lir_op_t op,
                           scc_x86_operand_value_t dst,
                           scc_x86_operand_value_t src0,
                           scc_x86_operand_value_t src1, u8 size) {
    (void)size;
    emit_copy_if_needed(isel, dst, src0, size);
    dst.size = size;
    src0.size = size;
    src1.size = size;

    bool is_imm = (src1.kind == SCC_X86_OPR_IMM);
    scc_x86_iform_t iform;
    switch (op) {
    case SCC_LIR_ADD:
        iform = is_imm ? SCC_X86_IFORM_ADD_GPRV_IMMZ
                       : SCC_X86_IFORM_ADD_GPRV_GPRV_03;
        break;
    case SCC_LIR_SUB:
        iform = is_imm ? SCC_X86_IFORM_SUB_GPRV_IMMZ
                       : SCC_X86_IFORM_SUB_GPRV_GPRV_2B;
        break;
    case SCC_LIR_AND:
        iform = is_imm ? SCC_X86_IFORM_AND_GPRV_IMMZ
                       : SCC_X86_IFORM_AND_GPRV_GPRV_23;
        break;
    case SCC_LIR_OR:
        iform =
            is_imm ? SCC_X86_IFORM_OR_GPRV_IMMZ : SCC_X86_IFORM_OR_GPRV_GPRV_0B;
        break;
    case SCC_LIR_XOR:
        iform = is_imm ? SCC_X86_IFORM_XOR_GPRV_IMMZ
                       : SCC_X86_IFORM_XOR_GPRV_GPRV_33;
        break;
    default:
        UNREACHABLE();
    }
    add_instr_2(isel, iform, dst, src1, size);
}

void scc_x86_emit_move(scc_x86_64_isel_t *isel, scc_x86_operand_value_t dst_reg,
                       scc_x86_operand_value_t src, u8 size) {
    if (size == 0) {
        size = dst_reg.size;
    }
    if (dst_reg.size != src.size) {
        LOG_WARN("Mismatched register sizes for move %d != %d", dst_reg.size,
                 src.size);
    }
    Assert(dst_reg.kind == SCC_X86_OPR_REG);
    if (src.kind == SCC_X86_OPR_REG) {
        add_instr_2(isel, SCC_X86_IFORM_MOV_GPRV_GPRV_8B, dst_reg, src, size);
    } else if (src.kind == SCC_X86_OPR_IMM) {
        add_instr_2(isel, SCC_X86_IFORM_MOV_GPRV_IMMV, dst_reg, src, size);
    } else if (src.kind == SCC_X86_OPR_MEM ||
               (src.kind == SCC_X86_OPR_RELOC &&
                src.reloc.target == SCC_X86_RELOC_TARGET_SYMBOL)) {
        add_instr_2(isel, SCC_X86_IFORM_LEA_GPRV_AGEN, dst_reg, src, size);
    } else {
        Panic("emit_move: unsupported src kind %d", src.kind);
    }
}

void scc_x86_emit_load(scc_x86_64_isel_t *isel, scc_x86_operand_value_t dst,
                       scc_x86_operand_value_t src, u8 size) {
    if (size == 0) {
        size = dst.size;
    }
    if (dst.size != src.size) {
        LOG_WARN("Mismatched register sizes for store %d != %d", dst.size,
                 src.size);
    }
    if (dst.kind != SCC_X86_OPR_REG) {
        scc_x86_operand_value_t tmp_reg = new_vreg_temp(isel);
        scc_x86_emit_move(isel, tmp_reg, dst, size);
        dst = tmp_reg;
    }
    scc_x86_operand_value_t mem_op;
    if (src.kind == SCC_X86_OPR_REG) {
        // 地址在寄存器中 -> 构造 [reg]
        mem_op = (scc_x86_operand_value_t){
            .kind = SCC_X86_OPR_MEM,
            .mem = {.base = src.reg,
                    .index = SCC_X86_REG_INVALID,
                    .scale = 1,
                    .disp = {.displacement = 0, .displacement_bits = size * 8}},
        };
    } else if (src.kind == SCC_X86_OPR_MEM) {
        mem_op = src;
    } else {
        Panic("emit_load: src must be REG or MEM");
    }
    add_instr_2(isel, SCC_X86_IFORM_MOV_GPRV_MEMV, dst, mem_op, size);
}

void scc_x86_emit_store(scc_x86_64_isel_t *isel, scc_x86_operand_value_t dst,
                        scc_x86_operand_value_t src, u8 size) {
    if (size == 0) {
        size = dst.size;
    }
    if (dst.size != src.size) {
        LOG_WARN("Mismatched register sizes for store %d != %d", dst.size,
                 src.size);
    }
    if (src.kind != SCC_X86_OPR_REG) {
        scc_x86_operand_value_t tmp_reg = new_vreg_temp(isel);
        scc_x86_emit_move(isel, tmp_reg, src, size);
        src = tmp_reg;
    }
    scc_x86_operand_value_t mem_op;
    if (dst.kind == SCC_X86_OPR_REG) {
        mem_op = (scc_x86_operand_value_t){
            .kind = SCC_X86_OPR_MEM,
            .mem = {.base = dst.reg,
                    .index = SCC_X86_REG_INVALID,
                    .scale = 1,
                    .disp = {.displacement = 0, .displacement_bits = 0}}};
    } else if (dst.kind == SCC_X86_OPR_MEM) {
        mem_op = dst;
    } else {
        Panic("emit_store: dst_addr must be REG or MEM");
    }
    mem_op.size = size;
    src.size = size;
    add_instr_2(isel, SCC_X86_IFORM_MOV_MEMV_GPRV, mem_op, src, size);
}

static void emit_load_addr(scc_x86_64_isel_t *isel, scc_x86_operand_value_t dst,
                           scc_x86_operand_value_t base,
                           scc_x86_operand_value_t index, int scale,
                           i64 offset) {
    usize size = dst.size;
    // 前置断言：dst 必须是寄存器
    Assert(dst.kind == SCC_X86_OPR_REG);
    // scale 必须是 1,2,4,8 之一
    Assert(scale == 1 || scale == 2 || scale == 4 || scale == 8);

    // ---- 处理 base ----
    scc_x86_operand_value_t base_reg = base;
    if (base.kind != SCC_X86_OPR_REG) {
        base_reg = new_vreg_temp(isel);
        scc_x86_emit_move(isel, base_reg, base, 8);
    }

    // ---- 处理 index * scale ----
    scc_x86_operand_value_t scaled_index = index;
    Assert(index.kind != SCC_X86_OPR_NONE);
    // 确保 index 在寄存器中
    if (index.kind != SCC_X86_OPR_REG) {
        scc_x86_operand_value_t index_tmp = new_vreg_temp(isel);
        scc_x86_emit_move(isel, index_tmp, index, 8);
        index = index_tmp;
    }

    // ---- 计算 base + scaled_index ----
    scc_x86_operand_value_t sum = base_reg;
    if (base_reg.kind == SCC_X86_OPR_REG &&
        scaled_index.kind == SCC_X86_OPR_REG) {
        if (dst.reg != base_reg.reg) {
            scc_x86_emit_move(isel, dst, base_reg, 8);
            sum = dst;
        }
        add_instr_2(isel, SCC_X86_IFORM_ADD_GPRV_GPRV_03, sum, scaled_index,
                    size);
    } else if (base_reg.kind == SCC_X86_OPR_REG) {
        if (dst.reg != base_reg.reg)
            scc_x86_emit_move(isel, dst, base_reg, 8);
        sum = dst;
    } else if (scaled_index.kind == SCC_X86_OPR_REG) {
        scc_x86_emit_move(isel, dst, scaled_index, 8);
        sum = dst;
    } else {
        // base 和 index 都无效 => 结果为 0
        scc_x86_emit_move(isel, dst, scc_x86_op_imm(0), 8);
        return;
    }

    // ---- 加上 offset ----
    if (offset != 0) {
        scc_x86_operand_value_t mem_op = build_mem_op(
            isel, sum, (scc_x86_operand_value_t){.kind = SCC_X86_OPR_NONE}, 1,
            offset);
        scc_x86_emit_move(isel, dst, mem_op, 8);
    } else if (sum.reg != dst.reg) {
        scc_x86_emit_move(isel, dst, sum, 8);
    }
}

static void sel_mir(scc_x86_64_isel_t *isel, const scc_lir_instr_t *instr) {
    scc_x86_operand_value_t dst = scc_x86_lir_val_to_mir_op(isel, &instr->to);
    scc_x86_operand_value_t src0 =
        scc_x86_lir_val_to_mir_op(isel, &instr->arg0);
    scc_x86_operand_value_t src1 =
        scc_x86_lir_val_to_mir_op(isel, &instr->arg1);
    u8 size = instr->size;

    switch (instr->op) {
        /* ---- 数据移动 ---- */
    case SCC_LIR_LOAD:
        // src0 是地址（可能是寄存器或内存操作数），dst 是寄存器
        scc_x86_emit_load(isel, dst, src0, size);
        break;
    case SCC_LIR_STORE:
        // src0 是要存储的值（寄存器），src1 是目标地址
        scc_x86_emit_store(isel, src1, src0, size);
        break;
    case SCC_LIR_MOV:
        // 纯粹的寄存器/立即数复制
        scc_x86_emit_move(isel, dst, src0, size);
        break;
    case SCC_LIR_LOAD_ADDR:
        // 计算地址，结果放入 dst（寄存器）
        emit_load_addr(isel, dst, src0, src1, instr->metadata.addr.scale,
                       instr->metadata.addr.offset);
        break;
    /* ---- 一元运算 ---- */
    case SCC_LIR_NEG:
        add_instr_1(isel, SCC_X86_IFORM_NEG_GPRV, dst, size);
        break;
    case SCC_LIR_NOT:
        add_instr_1(isel, SCC_X86_IFORM_NOT_GPRV, dst, size);
        break;
    /* ---- 算术/逻辑二元运算 ---- */
    case SCC_LIR_ADD:
    case SCC_LIR_SUB:
    case SCC_LIR_AND:
    case SCC_LIR_OR:
    case SCC_LIR_XOR:
        emit_binary_op(isel, instr->op, dst, src0, src1, size);
        break;

    case SCC_LIR_MUL:
        emit_copy_if_needed(isel, dst, src0, size);
        if (src1.kind == SCC_X86_OPR_IMM) {
            scc_x86_operand_value_t op = new_vreg_temp(isel);
            scc_x86_emit_move(isel, op, src1, size);
            src1 = op;
        }
        add_instr_2(isel, SCC_X86_IFORM_IMUL_GPRV_GPRV, dst, src1, size);
        break;

    case SCC_LIR_SHL:
    case SCC_LIR_SHR:
    case SCC_LIR_SAR: {
        emit_copy_if_needed(isel, dst, src0, size);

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
            add_instr_2(isel, iform, dst, src1, size);
        } else {
            scc_x86_operand_value_t cl = scc_x86_op_preg(SCC_X86_REG_CL);
            scc_x86_emit_move(isel, cl, src1, 1);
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
            add_instr_2(isel, iform, dst, cl, size);
        }
    } break;

    /* ---- 除法与取模 ---- */
    case SCC_LIR_DIV_S:
    case SCC_LIR_DIV_U:
    case SCC_LIR_REM_S:
    case SCC_LIR_REM_U: {
        scc_x86_operand_value_t rax = scc_x86_op_preg(SCC_X86_REG_RAX);
        scc_x86_operand_value_t rdx = scc_x86_op_preg(SCC_X86_REG_RDX);

        scc_x86_emit_move(isel, rax, src0, size);

        if (instr->op == SCC_LIR_DIV_S || instr->op == SCC_LIR_REM_S) {
            add_instr_0(isel, SCC_X86_IFORM_CQO);
        } else {
            scc_x86_operand_value_t zero = scc_x86_op_imm(0);
            scc_x86_emit_move(isel, rdx, zero, size);
        }

        scc_x86_iform_t div_if =
            (instr->op == SCC_LIR_DIV_S || instr->op == SCC_LIR_REM_S)
                ? SCC_X86_IFORM_IDIV_GPRV
                : SCC_X86_IFORM_DIV_GPRV;
        add_instr_1(isel, div_if, src1, size);

        if (instr->op == SCC_LIR_REM_S || instr->op == SCC_LIR_REM_U)
            scc_x86_emit_move(isel, dst, rdx, size);
        else
            scc_x86_emit_move(isel, dst, rax, size);
    } break;

    /* ---- 比较指令 ---- */
    case SCC_LIR_CMP: {
        if (scc_x86_op_is_vreg(&src0) && src1.kind == SCC_X86_OPR_IMM)
            add_instr_2(isel, SCC_X86_IFORM_CMP_GPRV_IMMZ, src0, src1, size);
        else if (scc_x86_op_is_vreg(&src0) && scc_x86_op_is_vreg(&src1))
            add_instr_2(isel, SCC_X86_IFORM_CMP_GPRV_GPRV_3B, src0, src1, size);
        else
            UNREACHABLE();

        scc_x86_iform_t setcc = cond_to_setcc(instr->metadata.cond);
        add_instr_1(isel, setcc, dst, size);
        if (size > 1) {
            scc_x86_operand_value_t one = scc_x86_op_imm(1);
            add_instr_2(isel, SCC_X86_IFORM_AND_GPRV_IMMZ, dst, one, size);
        }
    } break;

    /* ---- 条件分支 ---- */
    case SCC_LIR_BR: {
        scc_x86_operand_value_t true_bb =
            scc_x86_op_reloc_block(instr->metadata.br.true_target, 0);
        scc_x86_operand_value_t false_bb =
            scc_x86_op_reloc_block(instr->metadata.br.false_target, 0);

        add_instr_2(isel, SCC_X86_IFORM_TEST_GPRV_GPRV, src0, src0, size);
        add_instr_1(isel, SCC_X86_IFORM_JNZ_RELBRZ, true_bb, size);
        add_instr_1(isel, SCC_X86_IFORM_JMP_RELBRZ, false_bb, size);
    } break;

    case SCC_LIR_JMP: {
        scc_x86_operand_value_t jmp_bb =
            scc_x86_op_reloc_block(instr->metadata.jmp_target, 0);
        add_instr_1(isel, SCC_X86_IFORM_JMP_RELBRZ, jmp_bb, size);
    } break;

    /* ---- 栈分配 ---- */
    case SCC_LIR_ALLOCA: {
        scc_x86_operand_value_t op =
            scc_x86_lir_val_to_mir_op(isel, &instr->to);
        scc_mir_x86_instr_t x86instr;
        x86instr.instr.opcode = SCC_MIR_PSEUDO_ALLOCA;
        Assert(op.kind == SCC_X86_OPR_REG);
        x86instr.instr.data.alloc.vreg = op.reg;
        x86instr.instr.data.alloc.size = instr->metadata.alloca.size_bytes;
        x86instr.instr.data.alloc.align = instr->metadata.alloca.align_bytes;
        scc_vec_push(isel->instrs, x86instr);
        scc_mir_vreg_map2slot(isel->func, instr->to.data.reg,
                              instr->metadata.alloca.size_bytes,
                              instr->metadata.alloca.align_bytes
                                  ? instr->metadata.alloca.align_bytes
                                  : 8);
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
        TODO();
        // 假设函数指针的 LIR 值在某个 vreg 中
        // scc_x86_operand_value_t func_ptr_op =
        //     scc_x86_lir_val_to_mir_op(isel, &func_ptr_val);
        // scc_x86_operand_value_t temp_reg = new_vreg_temp(isel);
        // scc_x86_emit_lea(isel, temp_reg, func_ptr_op); // 确保得到地址
        // emit_indirect_call(isel, temp_reg);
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
            scc_x86_lir_val_to_mir_op(isel, &dest_val);
        scc_x86_emit_move(isel, scc_x86_op_preg(SCC_X86_REG_RDI), dest_op, 8);

        // 将 src 的地址放入 RSI
        scc_x86_operand_value_t src_op =
            scc_x86_lir_val_to_mir_op(isel, &src_val);
        scc_x86_emit_move(isel, scc_x86_op_preg(SCC_X86_REG_RSI), src_op, 8);

        // 长度处理保持不变...
        scc_x86_operand_value_t len_op =
            scc_x86_lir_val_to_mir_op(isel, &instr->metadata.memcpy.size);
        scc_x86_emit_move(isel, scc_x86_op_preg(SCC_X86_REG_RCX), len_op, 8);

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
            const scc_lir_instr_t *ins = &scc_vec_at(*instrs, i);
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
