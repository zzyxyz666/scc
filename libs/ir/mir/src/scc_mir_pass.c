#include <core_pass/scc_reg_alloc.h>
#include <scc_mir_module.h>

extern scc_reg_alloc_t x86_reg_alloc_hooks;

void scc_mir_pass(scc_mir_module_t *mir_module) {
    scc_reg_alloc(&x86_reg_alloc_hooks, mir_module);
}
