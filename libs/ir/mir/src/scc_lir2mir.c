#include <scc_lir2mir.h>

extern void scc_isel_x86_64(scc_mir_module_t *mir_module,
                            const scc_lir_module_t *lir_module);

void scc_lir2mir(scc_mir_module_t *mir_module,
                 const scc_lir_module_t *lir_module) {
    // FIXME hack cfg module
    mir_module->cfg_module = lir_module->cfg_module;
    // TODO using target ABI choice it
    scc_isel_x86_64(mir_module, lir_module);
}
