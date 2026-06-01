/**
 * @file scc_lir_dump.c
 * @brief LIR 文本 dump 实现
 */

#include "scc_lir_dump.h"
#include <scc_core.h>

static const char *op_to_string(scc_lir_op_t op) {
    static const char *op_names[] = {
        [SCC_LIR_MOV] = "mov",
        [SCC_LIR_LOAD] = "load",
        [SCC_LIR_LOAD_ADDR] = "load.addr",
        [SCC_LIR_STORE] = "store",
        [SCC_LIR_ADD] = "add",
        [SCC_LIR_SUB] = "sub",
        [SCC_LIR_MUL] = "mul",
        [SCC_LIR_DIV_S] = "div.s",
        [SCC_LIR_DIV_U] = "div.u",
        [SCC_LIR_REM_S] = "rem.s",
        [SCC_LIR_REM_U] = "rem.u",
        [SCC_LIR_AND] = "and",
        [SCC_LIR_OR] = "or",
        [SCC_LIR_XOR] = "xor",
        [SCC_LIR_SHL] = "shl",
        [SCC_LIR_SHR] = "shr",
        [SCC_LIR_SAR] = "sar",
        [SCC_LIR_NEG] = "neg",
        [SCC_LIR_NOT] = "not",
        [SCC_LIR_FADD] = "fadd",
        [SCC_LIR_FSUB] = "fsub",
        [SCC_LIR_FMUL] = "fmul",
        [SCC_LIR_FDIV] = "fdiv",
        [SCC_LIR_FNEG] = "fneg",
        [SCC_LIR_FCVT] = "fcvt",
        [SCC_LIR_CMP] = "cmp",
        [SCC_LIR_BR] = "br",
        [SCC_LIR_JMP] = "jmp",
        [SCC_LIR_JMP_INDIRECT] = "jmp.indirect",
        [SCC_LIR_CALL] = "call",
        [SCC_LIR_CALL_INDIRECT] = "call.indirect",
        [SCC_LIR_RET] = "ret",
        [SCC_LIR_PARALLEL_COPY] = "parallel_copy",
        [SCC_LIR_VA_START] = "va_start",
        [SCC_LIR_VA_ARG] = "va_arg",
        [SCC_LIR_VA_END] = "va_end",
        [SCC_LIR_VA_COPY] = "va_copy",
        [SCC_LIR_ALLOCA] = "alloca",
        [SCC_LIR_EXTEND] = "extend",
        [SCC_LIR_MEMCPY] = "memcpy",
        [SCC_LIR_MEMSET] = "memset",
        [SCC_LIR_NOP] = "nop",
    };
    return op_names[op];
}

static const char *cond_to_string(scc_lir_cond_t cond) {
    static const char *names[] = {
        [SCC_LIR_COND_EQ] = "eq",   [SCC_LIR_COND_NE] = "ne",
        [SCC_LIR_COND_SLT] = "slt", [SCC_LIR_COND_SLE] = "sle",
        [SCC_LIR_COND_SGT] = "sgt", [SCC_LIR_COND_SGE] = "sge",
        [SCC_LIR_COND_ULT] = "ult", [SCC_LIR_COND_ULE] = "ule",
        [SCC_LIR_COND_UGT] = "ugt", [SCC_LIR_COND_UGE] = "uge",
        [SCC_LIR_COND_FEQ] = "feq", [SCC_LIR_COND_FNE] = "fne",
        [SCC_LIR_COND_FLT] = "flt", [SCC_LIR_COND_FLE] = "fle",
        [SCC_LIR_COND_FGT] = "fgt", [SCC_LIR_COND_FGE] = "fge",
    };
    return names[cond];
}

static void dump_operand(scc_lir_dump_ctx_t *ctx, const scc_lir_val_t *op) {
    scc_tree_dump_t *td = ctx->dump_ctx;

    switch (op->kind) {
    case SCC_LIR_INSTR_KIND_NONE:
        scc_tree_dump_append(td, "_");
        break;
    case SCC_LIR_INSTR_KIND_ARG:
        scc_tree_dump_append_fmt(td, "arg[%u]", op->data.arg);
        break;
    case SCC_LIR_INSTR_KIND_VREG:
        scc_tree_dump_append_fmt(td, "%%%u", op->data.reg);
        break;
    case SCC_LIR_INSTR_KIND_IMM:
        // TODO hack ap
        scc_tree_dump_append_fmt(td, "%lld", op->data.imm.data.digit);
        break;
    case SCC_LIR_INSTR_KIND_FIMM:
        TODO();
        scc_tree_dump_append_fmt(td, "%lf", op->data.fimm);
        break;
    case SCC_LIR_INSTR_KIND_SYMBOL:
        scc_tree_dump_append_fmt(td, "@%s",
                                 op->data.symbol ? op->data.symbol : "<null>");
        break;
    default:
        scc_tree_dump_append(td, "<?>");
    }
}

static void dump_size_ext(scc_lir_dump_ctx_t *ctx, u8 size, scc_lir_ext_t ext) {
    scc_tree_dump_t *td = ctx->dump_ctx;
    const char *size_str = "";
    if (size == SCC_LIR_SIZE_8)
        size_str = "8";
    else if (size == SCC_LIR_SIZE_16)
        size_str = "16";
    else if (size == SCC_LIR_SIZE_32)
        size_str = "32";
    else if (size == SCC_LIR_SIZE_64)
        size_str = "64";
    else
        size_str = "sz(?)";

    const char *ext_str = "";
    if (ext == SCC_LIR_EXT_SEXT)
        ext_str = ".s";
    else if (ext == SCC_LIR_EXT_ZEXT)
        ext_str = ".u";
    else if (ext == SCC_LIR_EXT_FLOAT)
        ext_str = ".f";

    if (size_str[0] || ext_str[0]) {
        scc_tree_dump_append_fmt(td, ".%s%s", size_str, ext_str);
    }
}

void scc_lir_dump_ins(scc_lir_dump_ctx_t *ctx, const scc_lir_instr_t *ins) {
    Assert(ctx != nullptr && ins != nullptr);
    scc_tree_dump_t *td = ctx->dump_ctx;

    scc_tree_dump_begin_line(td);
    scc_tree_dump_append(td, "  ");
    // 输出操作码（带节点颜色）
    scc_tree_dump_node(td, "%s", op_to_string(ins->op));

    // 输出宽度和扩展标志
    dump_size_ext(ctx, ins->size_bits, ins->ext);
    scc_tree_dump_append(td, " ");

    switch (ins->op) {
    case SCC_LIR_MOV:
    case SCC_LIR_LOAD:
        dump_operand(ctx, &ins->to);
        scc_tree_dump_append(td, " <- ");
        dump_operand(ctx, &ins->arg0);
        break;
    case SCC_LIR_LOAD_ADDR:
        // base + index * scale + offset
        dump_operand(ctx, &ins->to);
        scc_tree_dump_append(td, " <- (");
        dump_operand(ctx, &ins->arg0); // base
        scc_tree_dump_append(td, " + ");
        dump_operand(ctx, &ins->arg1); // index
        scc_tree_dump_append_fmt(td, " * %d + %lld)", ins->metadata.addr.scale,
                                 ins->metadata.addr.offset);
        break;
    case SCC_LIR_NEG:
    case SCC_LIR_NOT:
    case SCC_LIR_FNEG:
    case SCC_LIR_FCVT:
        dump_operand(ctx, &ins->to);
        scc_tree_dump_append(td, ", ");
        dump_operand(ctx, &ins->arg0);
        break;
    case SCC_LIR_ALLOCA:
        scc_tree_dump_append_fmt(td, "(sz=%zd,al=%zd) => ",
                                 ins->metadata.alloca.size_bits,
                                 ins->metadata.alloca.align_bits);
        dump_operand(ctx, &ins->to);
        break;
    case SCC_LIR_EXTEND: {
        const char *ext_name = "";
        switch (ins->ext) {
        case SCC_LIR_EXT_ZEXT:
            ext_name = "zext";
            break;
        case SCC_LIR_EXT_SEXT:
            ext_name = "sext";
            break;
        default:
            ext_name = "ext";
            break;
        }
        scc_tree_dump_append_fmt(td, "%s(%d<-%d) ", ext_name, ins->size_bits,
                                 ins->metadata.extend.from_size_bits);
        dump_operand(ctx, &ins->to);
        scc_tree_dump_append(td, " <- ");
        dump_operand(ctx, &ins->arg0);
        break;
    }
    // case SCC_LIR_STORE_ADDR:
    case SCC_LIR_STORE:
        dump_operand(ctx, &ins->arg0);
        scc_tree_dump_append(td, " -> ");
        dump_operand(ctx, &ins->arg1);
        break;
    case SCC_LIR_ADD:
    case SCC_LIR_SUB:
    case SCC_LIR_MUL:
    case SCC_LIR_DIV_S:
    case SCC_LIR_DIV_U:
    case SCC_LIR_REM_S:
    case SCC_LIR_REM_U:
    case SCC_LIR_AND:
    case SCC_LIR_OR:
    case SCC_LIR_XOR:
    case SCC_LIR_SHL:
    case SCC_LIR_SHR:
    case SCC_LIR_SAR:
    case SCC_LIR_FADD:
    case SCC_LIR_FSUB:
    case SCC_LIR_FMUL:
    case SCC_LIR_FDIV:
        dump_operand(ctx, &ins->to);
        scc_tree_dump_append(td, ", ");
        dump_operand(ctx, &ins->arg0);
        scc_tree_dump_append(td, ", ");
        dump_operand(ctx, &ins->arg1);
        break;
    case SCC_LIR_CMP:
        dump_operand(ctx, &ins->to);
        scc_tree_dump_append_fmt(td, ", %s, ",
                                 cond_to_string(ins->metadata.cond));
        dump_operand(ctx, &ins->arg0);
        scc_tree_dump_append(td, ", ");
        dump_operand(ctx, &ins->arg1);
        break;
    case SCC_LIR_BR:
        dump_operand(ctx, &ins->arg0);
        scc_tree_dump_append_fmt(td, ", BB#%zu, BB#%zu",
                                 ins->metadata.br.true_target,
                                 ins->metadata.br.false_target);
        break;
    case SCC_LIR_JMP:
        scc_tree_dump_append_fmt(td, "#BB%d", ins->metadata.jmp_target);
        break;
    case SCC_LIR_JMP_INDIRECT:
        dump_operand(ctx, &ins->arg0);
        break;
    case SCC_LIR_CALL:
    case SCC_LIR_CALL_INDIRECT: {
        const struct scc_lir_call *c = &ins->metadata.call;
        if (c->ret_vreg.kind != SCC_LIR_INSTR_KIND_NONE) {
            dump_operand(ctx, &c->ret_vreg);
            scc_tree_dump_append(td, " = ");
        }

        scc_tree_dump_append(td, "call ");
        if (ins->op == SCC_LIR_CALL) {
            scc_tree_dump_append_fmt(
                td, "@%s", c->callee_name ? c->callee_name : "<null>");
        } else {
            dump_operand(ctx, &c->callee_target);
        }
        scc_tree_dump_append(td, "(");
        for (u8 i = 0; i < c->arg_count; i++) {
            if (i > 0)
                scc_tree_dump_append(td, ", ");
            dump_operand(ctx, &c->args[i]);
        }
        scc_tree_dump_append_fmt(td, ") clobber=0x%llx",
                                 (unsigned long long)c->clobber_mask);
    } break;
    case SCC_LIR_RET:
        if (ins->metadata.ret_val.kind != SCC_LIR_INSTR_KIND_NONE) {
            dump_operand(ctx, &ins->metadata.ret_val);
        }
        break;
    case SCC_LIR_PARALLEL_COPY: {
        const struct scc_lir_parallel_copy *pc = &ins->metadata.parallel_copy;
        scc_tree_dump_append(td, "[");
        for (u8 i = 0; i < pc->num_copies; i++) {
            if (i > 0)
                scc_tree_dump_append(td, ", ");
            dump_operand(ctx, &pc->dests[i]);
            scc_tree_dump_append(td, " <- ");
            dump_operand(ctx, &pc->srcs[i]);
        }
        scc_tree_dump_append(td, "]");
        break;
    }
    case SCC_LIR_VA_START:
        dump_operand(ctx, &ins->metadata.va_start.ap);
        scc_tree_dump_append(td, ", ");
        dump_operand(ctx, &ins->metadata.va_start.last);
        break;
    case SCC_LIR_VA_ARG:
        dump_operand(ctx, &ins->metadata.va_arg.to);
        scc_tree_dump_append(td, " = va_arg ");
        dump_operand(ctx, &ins->metadata.va_arg.ap);
        scc_tree_dump_append_fmt(
            td, ", size=%u, align=%u, float=%d", ins->metadata.va_arg.type_size,
            ins->metadata.va_arg.type_align, ins->metadata.va_arg.is_float);
        break;
    case SCC_LIR_VA_END:
        dump_operand(ctx, &ins->metadata.va_end.ap);
        break;
    case SCC_LIR_VA_COPY:
        dump_operand(ctx, &ins->metadata.va_copy.dest);
        scc_tree_dump_append(td, ", ");
        dump_operand(ctx, &ins->metadata.va_copy.src);
        break;
    case SCC_LIR_MEMCPY:
        dump_operand(ctx, &ins->metadata.memcpy.dest);
        scc_tree_dump_append(td, ", ");
        dump_operand(ctx, &ins->metadata.memcpy.src);
        scc_tree_dump_append(td, ", ");
        dump_operand(ctx, &ins->metadata.memcpy.size);
        break;
    case SCC_LIR_MEMSET:
        dump_operand(ctx, &ins->metadata.memset.dest);
        scc_tree_dump_append(td, ", ");
        dump_operand(ctx, &ins->metadata.memset.value);
        scc_tree_dump_append(td, ", ");
        dump_operand(ctx, &ins->metadata.memset.size);
        break;
    case SCC_LIR_NOP:
        break;
    }
}

void scc_lir_dump_bblock(scc_lir_dump_ctx_t *ctx, const scc_lir_bblock_t *bb) {
    Assert(ctx != nullptr && bb != nullptr);
    scc_tree_dump_t *td = ctx->dump_ctx;

    // 基本块头部
    scc_tree_dump_begin_line(td);
    scc_tree_dump_node(td, "#BB%zu", bb->id);
    if (bb->name) {
        scc_tree_dump_append_fmt(td, " (%s)", bb->name);
    }
    scc_tree_dump_append(td, ":");

    // 输出每条指令
    scc_lir_instr_vec_t *instrs = SCC_LIR_BBLOCK_VALUES(bb);
    scc_vec_foreach(*instrs, i) {
        const scc_lir_instr_t *ins = &scc_vec_at(*instrs, i);
        scc_lir_dump_ins(ctx, ins);
    }
}

void scc_lir_dump_func(scc_lir_dump_ctx_t *ctx, const scc_lir_func_t *func) {
    Assert(ctx != nullptr && func != nullptr);
    scc_tree_dump_t *td = ctx->dump_ctx;

    scc_lir_func_meta_t *meta = SCC_LIR_FUNC_META(func);
    // 函数头部
    scc_tree_dump_begin_line(td);
    scc_tree_dump_node(td, "func @%s%s", func->name ? func->name : "<anon>",
                       meta->is_va_arg ? "(...)" : "()");
    scc_tree_dump_append_fmt(td, " (vregs: %u, frame: %d)", meta->vregs_count,
                             meta->frame_size);
    if (meta->attr != SCC_LIR_ATTR_NONE) {
        scc_tree_dump_append(td, " [attr:");
        if (meta->attr & SCC_LIR_ATTR_STATIC)
            scc_tree_dump_append(td, " static");
        if (meta->attr & SCC_LIR_ATTR_WEAK)
            scc_tree_dump_append(td, " weak");
        scc_tree_dump_append(td, " ]");
    }
    scc_tree_dump_append(td, " {");

    // 输出所有基本块
    scc_vec_foreach(func->bblocks, i) {
        scc_cfg_bblock_id_t id = scc_vec_at(func->bblocks, i);
        const scc_cfg_bblock_t *bb =
            scc_cfg_module_unsafe_get_bblock(&ctx->lir_module->cfg_module, id);
        scc_lir_dump_bblock(ctx, bb);
    }

    scc_tree_dump_begin_line(td);
    scc_tree_dump_append(td, "}");
}

void scc_lir_dump_module(scc_lir_dump_ctx_t *ctx) {
    scc_vec_foreach(ctx->lir_module->cfg_module.symbols, i) {
        // FIXME 0 is null
        if (i == 0)
            continue;
        scc_lir_symbol_t *sym =
            &scc_vec_at(ctx->lir_module->cfg_module.symbols, i);
        scc_tree_dump_begin_line(ctx->dump_ctx);
        scc_tree_dump_node(ctx->dump_ctx, "symbol");
        scc_lir_symbol_meta_t *meta = SCC_LIR_SYMBOL_META(sym);
        scc_tree_dump_append_fmt(ctx->dump_ctx, " %s", sym->name);
        if (sym->kind == SCC_CFG_SYMBOL_KIND_DATA) {
            scc_tree_dump_append_fmt(ctx->dump_ctx, "(size=%zu)",
                                     meta->data.size);
        }
    }
    scc_vec_foreach(ctx->lir_module->cfg_module.funcs, i) {
        if (i == 0)
            continue;
        scc_lir_dump_func(ctx,
                          &scc_vec_at(ctx->lir_module->cfg_module.funcs, i));
    }
}
