#include <scc_mir_dump.h>

void scc_x86_instr_dump(scc_tree_dump_t *dump, const scc_mir_instr_t *instr);

void scc_mir_dump_instr(scc_mir_dump_ctx_t *ctx, const scc_mir_instr_t *ins) {
    scc_tree_dump_t *td = ctx->dump_ctx;
    scc_tree_dump_begin_line(td);
    if (ins->opcode >= 0) {
        scc_x86_instr_dump(td, ins);
        return;
    }

    switch (ins->opcode) {
    case SCC_MIR_PSUEDO_ALLOCA:
        scc_tree_dump_node(td, "  @alloca");
        scc_tree_dump_append_fmt(td, "(%d)", ins->operands[1].imm);
        if (ins->operands[0].kind == SCC_MIR_OP_VREG) {
            scc_tree_dump_append_fmt(td, " %%%d", ins->operands[0].vreg);
        } else if (ins->operands[0].kind == SCC_MIR_OP_STACK_SLOT) {
            scc_tree_dump_append_fmt(td, " [%d]", ins->operands[0].stack_slot);
        } else {
            scc_tree_dump_append(td, "<alloced>");
        }
        break;
    default:
        break;
    }
}

void scc_mir_dump_bblock(scc_mir_dump_ctx_t *ctx, const scc_mir_bblock_t *bb) {
    Assert(ctx != nullptr && bb != nullptr);
    scc_tree_dump_t *td = ctx->dump_ctx;

    // 基本块头部
    scc_tree_dump_begin_line(td);
    scc_tree_dump_branch(td, "#BB%zu", bb->id);
    if (bb->name) {
        scc_tree_dump_append_fmt(td, " (%s)", bb->name);
    }
    scc_tree_dump_append(td, ":");

    // 输出每条指令
    scc_mir_instr_vec_t *instrs = SCC_MIR_BBLOCK_VALUES(bb);
    scc_vec_foreach(*instrs, i) {
        const scc_mir_instr_t *ins = &scc_vec_at(*instrs, i);
        scc_mir_dump_instr(ctx, ins);
    }
}

void scc_mir_dump_func(scc_mir_dump_ctx_t *ctx, const scc_mir_func_t *func) {
    Assert(ctx != nullptr && func != nullptr);
    scc_tree_dump_t *td = ctx->dump_ctx;

    scc_mir_func_meta_t *meta = SCC_MIR_FUNC_META(func);
    // 函数头部
    scc_tree_dump_begin_line(td);
    scc_tree_dump_node(td, "func @%s", func->name ? func->name : "<anon>");

    // 输出所有基本块
    scc_vec_foreach(func->bblocks, i) {
        scc_cfg_bblock_id_t id = scc_vec_at(func->bblocks, i);
        const scc_cfg_bblock_t *bb =
            scc_cfg_module_unsafe_get_bblock(&ctx->mir_module->cfg_module, id);
        scc_mir_dump_bblock(ctx, bb);
    }
}

void scc_mir_dump_module(scc_mir_dump_ctx_t *ctx) {
    scc_vec_foreach(ctx->mir_module->cfg_module.symbols, i) {
        // FIXME 0 is null
        if (i == 0)
            continue;
        scc_cfg_symbol_t *sym =
            &scc_vec_at(ctx->mir_module->cfg_module.symbols, i);
        scc_tree_dump_begin_line(ctx->dump_ctx);
        scc_tree_dump_node(ctx->dump_ctx, "symbol");
        scc_tree_dump_append_fmt(ctx->dump_ctx, " %s", sym->name);
    }
    scc_vec_foreach(ctx->mir_module->cfg_module.funcs, i) {
        if (i == 0)
            continue;
        scc_mir_dump_func(ctx,
                          &scc_vec_at(ctx->mir_module->cfg_module.funcs, i));
    }
}
