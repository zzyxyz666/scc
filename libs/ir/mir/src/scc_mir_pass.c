#include <core_pass/scc_reg_alloc.h>
#include <scc_mir_module.h>
#include <scc_mir_pass.h>

extern scc_reg_alloc_op_t x86_reg_alloc_hooks;

void scc_mir_pass(scc_mir_module_t *mir_module, scc_mir_pass_stage_t stage) {
    scc_reg_alloc_ctx_t reg_alloc_ctx = {
        .func_meta = nullptr, .instrs = nullptr, .ops = &x86_reg_alloc_hooks};
    scc_reg_alloc(&reg_alloc_ctx, mir_module);
}
