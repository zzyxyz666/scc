#include <arch/scc_x86_isel.h>

#include <x86/scc_x86_iform.c>
#include <x86/scc_x86_reg.c>

static const char *preg_name(int preg_id) {
    if (preg_id < 1 || preg_id >= SCC_X86_REG_COUNT)
        return "???";
    return scc_x86_reg_table[preg_id].display_str;
}

void scc_x86_instr_dump(scc_tree_dump_t *td, const scc_mir_x86_instr_t *instr) {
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
            if (scc_x86_op_is_vreg(op))
                scc_tree_dump_append_fmt(td, "%%%d", scc_x86_op_get_vreg(op));
            else
                scc_tree_dump_append_fmt(td, "$%s", preg_name(op->reg));
            break;
        case SCC_X86_OPR_IMM:
            scc_tree_dump_append_fmt(td, "%ld", op->imm0);
            break;
        case SCC_X86_OPR_MEM:
            if (scc_x86_op_is_slot(op))
                scc_tree_dump_append_fmt(td, "[slot:%d]",
                                         scc_x86_op_slot_id(op));
            else
                scc_tree_dump_append_fmt(
                    td, "[sp %c %llu]",
                    op->mem.disp.displacement >= 0 ? '+' : '-',
                    op->mem.disp.displacement < 0 ? -op->mem.disp.displacement
                                                  : op->mem.disp.displacement);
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
            break;
        }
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
        // 默认作为绝对地址立即数（后续可优化为 RIP 相对）
        op = scc_x86_op_reloc_global_imm(val->data.symbol, 0);
        break;
    case SCC_LIR_INSTR_KIND_ARG:
        Assert(isel->abi_lowering.lower_param);
        isel->abi_lowering.lower_param(isel, val, &op);
        break;
    default:
        UNREACHABLE();
    }
    return op;
}

// 虚拟临时寄存器分配（简单递增）
static scc_x86_operand_value_t new_vreg_temp(scc_x86_64_isel_t *isel) {
    return scc_x86_op_vreg(scc_mir_alloc_vreg(isel->func));
}

void scc_x86_emit_move(scc_x86_64_isel_t *isel, scc_x86_operand_value_t dst,
                       scc_x86_operand_value_t src, u8 size) {
    scc_x86_operand_kind_t dst_kind = dst.kind;
    if (dst_kind == SCC_X86_OPR_RELOC) {
        dst_kind = dst.reloc.kind;
    }
    scc_x86_operand_kind_t src_kind = src.kind;
    if (src_kind == SCC_X86_OPR_RELOC) {
        src_kind = src.reloc.kind;
    }

    if (dst_kind == SCC_X86_OPR_REG) {
        if (src_kind == SCC_X86_OPR_REG) {
            add_instr_2(isel, SCC_X86_IFORM_MOV_GPRV_GPRV_8B, dst, src);
        } else if (src_kind == SCC_X86_OPR_IMM) {
            add_instr_2(isel,
                        (size == 8) ? SCC_X86_IFORM_MOV_GPRV_IMMZ
                                    : SCC_X86_IFORM_MOV_GPRV_IMMV,
                        dst, src);
        } else if (src_kind == SCC_X86_OPR_IMM && src.imm0 == 0) {
            // 特殊：符号作为立即数地址
            add_instr_2(isel, SCC_X86_IFORM_MOV_GPRV_IMMZ, dst, src);
        } else if (src_kind == SCC_X86_OPR_MEM) {
            add_instr_2(isel, SCC_X86_IFORM_MOV_GPRV_MEMV, dst, src);
        } else {
            UNREACHABLE();
        }
    } else if (dst_kind == SCC_X86_OPR_MEM) {
        if (src_kind == SCC_X86_OPR_REG) {
            add_instr_2(isel, SCC_X86_IFORM_MOV_MEMV_GPRV, dst, src);
        } else if (src_kind == SCC_X86_OPR_IMM) {
            add_instr_2(isel, SCC_X86_IFORM_MOV_MEMV_IMMZ, dst, src);
        } else if (src_kind == SCC_X86_OPR_IMM) {
            scc_x86_operand_value_t temp = new_vreg_temp(isel);
            add_instr_2(isel, SCC_X86_IFORM_MOV_GPRV_IMMZ, temp, src);
            add_instr_2(isel, SCC_X86_IFORM_MOV_MEMV_GPRV, dst, temp);
        } else if (src_kind == SCC_X86_OPR_MEM) {
            scc_x86_operand_value_t temp = new_vreg_temp(isel);
            scc_x86_emit_move(isel, temp, src, size);
            scc_x86_emit_move(isel, dst, temp, size);
        } else {
            UNREACHABLE();
        }
    } else {
        UNREACHABLE();
    }
}

static void emit_compare(scc_x86_64_isel_t *isel, scc_x86_operand_value_t op0,
                         scc_x86_operand_value_t op1, u8 size) {
    (void)size;
    if (scc_x86_op_is_vreg(&op0) && op1.kind == SCC_X86_OPR_IMM) {
        add_instr_2(isel, SCC_X86_IFORM_CMP_GPRV_IMMZ, op0, op1);
    } else if (scc_x86_op_is_vreg(&op0) && scc_x86_op_is_vreg(&op1)) {
        add_instr_2(isel, SCC_X86_IFORM_CMP_GPRV_GPRV_3B, op0, op1);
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
    add_instr_2(isel, iform, dst, src1);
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
    case SCC_LIR_MOV:
        scc_x86_emit_move(isel, dst, src0, size);
        break;
    case SCC_LIR_LOAD:
        // TODO check valid
        scc_x86_emit_move(isel, dst, src0, size);
        break;
    case SCC_LIR_STORE:
        // TODO check valid
        scc_x86_emit_move(isel, src1, src0, size);
        break;
    case SCC_LIR_STORE_ADDR:
        TODO();
        break;
    case SCC_LIR_LOAD_ADDR:
        add_instr_2(isel, SCC_X86_IFORM_LEA_GPRV_AGEN, dst, src0);
        break;

    /* ---- 一元运算 ---- */
    case SCC_LIR_NEG:
        add_instr_1(isel, SCC_X86_IFORM_NEG_GPRV, dst);
        break;
    case SCC_LIR_NOT:
        add_instr_1(isel, SCC_X86_IFORM_NOT_GPRV, dst);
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
        add_instr_2(isel, SCC_X86_IFORM_IMUL_GPRV_GPRV, dst, src1);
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
            add_instr_2(isel, iform, dst, src1);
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
            add_instr_2(isel, iform, dst, cl);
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
        add_instr_1(isel, div_if, src1);

        if (instr->op == SCC_LIR_REM_S || instr->op == SCC_LIR_REM_U)
            scc_x86_emit_move(isel, dst, rdx, size);
        else
            scc_x86_emit_move(isel, dst, rax, size);
    } break;

    /* ---- 比较指令 ---- */
    case SCC_LIR_CMP: {
        if (scc_x86_op_is_vreg(&src0) && src1.kind == SCC_X86_OPR_IMM)
            add_instr_2(isel, SCC_X86_IFORM_CMP_GPRV_IMMZ, src0, src1);
        else if (scc_x86_op_is_vreg(&src0) && scc_x86_op_is_vreg(&src1))
            add_instr_2(isel, SCC_X86_IFORM_CMP_GPRV_GPRV_3B, src0, src1);
        else
            UNREACHABLE();

        scc_x86_iform_t setcc = cond_to_setcc(instr->metadata.cond);
        add_instr_1(isel, setcc, dst);
        if (size > 1) {
            scc_x86_operand_value_t one = scc_x86_op_imm(1);
            add_instr_2(isel, SCC_X86_IFORM_AND_GPRV_IMMZ, dst, one);
        }
    } break;

    /* ---- 条件分支 ---- */
    case SCC_LIR_BR: {
        scc_x86_operand_value_t true_bb =
            scc_x86_op_reloc_block(instr->metadata.br.true_target, 0);
        scc_x86_operand_value_t false_bb =
            scc_x86_op_reloc_block(instr->metadata.br.false_target, 0);

        add_instr_2(isel, SCC_X86_IFORM_TEST_GPRV_GPRV, src0, src0);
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
            scc_x86_lir_val_to_mir_op(isel, &instr->to);
        scc_mir_x86_instr_t x86instr;
        x86instr.instr.opcode = SCC_MIR_PSEUDO_ALLOCA;
        Assert(op.kind == SCC_X86_OPR_REG);
        x86instr.instr.data.alloc.vreg = op.reg;
        x86instr.instr.data.alloc.size = instr->size;
        x86instr.instr.data.alloc.align = 0;
        scc_vec_push(isel->instrs, x86instr);
        scc_mir_vreg_map2slot(isel->func, instr->to.data.reg, instr->size, 0);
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
    case SCC_LIR_RET: {
        Assert(isel->abi_lowering.lower_ret);
        isel->abi_lowering.lower_ret(isel, instr);
    } break;
    default: {
        UNREACHABLE();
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
