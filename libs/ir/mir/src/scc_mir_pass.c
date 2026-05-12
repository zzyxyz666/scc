#include <arch/x86_64_reg_alloc.h>
#include <target/scc_win64.h>

#include <core_pass/scc_frame_layout.h>
#include <core_pass/scc_reg_alloc.h>

#include <scc_mir_module.h>
#include <scc_mir_pass.h>

void scc_mir_pass(scc_mir_module_t *mir_module, scc_mir_pass_stage_t stage) {
    scc_reg_alloc_ctx_t reg_alloc_ctx = {
        .func = nullptr, .instrs = nullptr, .ops = {0}};
    scc_reg_alloc_fill_arch_x86(&reg_alloc_ctx.ops);
    scc_reg_alloc_fill_win_x64(&reg_alloc_ctx.ops);

    scc_reg_alloc(&reg_alloc_ctx, mir_module);
    if (stage == SCC_MIR_STAGE_REGALLOC) {
        return;
    }

    if (stage == SCC_MIR_STAGE_FRAME_LAYOUT) {
        return;
    }

    if (stage == SCC_MIR_STAGE_PROLOGUE_EPILOGUE) {
        return;
    }
}
