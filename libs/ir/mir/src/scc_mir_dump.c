#include <arch/scc_x86_mir.h>
#include <scc_mir_dump.h>

void scc_x86_instr_dump(scc_tree_dump_t *td, const scc_mir_func_t *func,
                        const scc_mir_x86_instr_t *instr);
void scc_mir_dump_bblock(scc_mir_dump_ctx_t *ctx, const scc_mir_func_t *func,
                         const scc_mir_bblock_t *bb) {
    Assert(ctx != nullptr && bb != nullptr);
    scc_tree_dump_t *td = ctx->dump_ctx;

    scc_tree_dump_begin_line(td);
    scc_tree_dump_branch(td, "#BB%zu", bb->id);
    if (bb->name) {
        scc_tree_dump_append_fmt(td, " (%s)", bb->name);
    }
    scc_tree_dump_append(td, ":");

    for (int i = 0; i < scc_vec_size(bb->values); i += 1) {
        scc_tree_dump_begin_line(td);
        scc_mir_instr_t *instr =
            scc_vec_sized_at_ptr(bb->values, ctx->mir_module->instr_size, i);
        if (instr->opcode < 0) {
            switch (instr->opcode) {
            case SCC_MIR_PSEUDO_ALLOCA:
                scc_tree_dump_append_fmt(td, "  alloca(%d)",
                                         instr->data.alloc.size_bits);
                break;
            default:
                break;
            }
        } else {
            scc_x86_instr_dump(td, func, (void *)instr);
        }
    }
}

void scc_mir_dump_func(scc_mir_dump_ctx_t *ctx, const scc_mir_func_t *func) {
    Assert(ctx != nullptr && func != nullptr);
    scc_tree_dump_t *td = ctx->dump_ctx;

    scc_mir_func_meta_t *meta = SCC_MIR_FUNC_META(func);
    scc_tree_dump_begin_line(td);
    scc_tree_dump_node(td, "func @%s", func->name ? func->name : "<anon>");

    scc_vec_foreach(func->bblocks, i) {
        scc_cfg_bblock_id_t id = scc_vec_at(func->bblocks, i);
        const scc_cfg_bblock_t *bb =
            scc_cfg_module_unsafe_get_bblock(&ctx->mir_module->cfg_module, id);
        scc_mir_dump_bblock(ctx, func, bb);
    }
}

void scc_mir_dump_module(scc_mir_dump_ctx_t *ctx) {
    scc_vec_foreach(ctx->mir_module->cfg_module.symbols, i) {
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
