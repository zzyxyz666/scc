#include <arch/x86_64_isel.h>
#include <scc_lir2mir.h>
#include <target/scc_win64.h>

void scc_lir2mir(scc_mir_module_t *mir_module,
                 const scc_lir_module_t *lir_module) {
    // FIXME hack cfg module
    mir_module->cfg_module = lir_module->cfg_module;

    scc_x86_64_isel_t isel;
    scc_win_pc_x64_abi_lowering(&isel.abi_lowering);
    scc_isel_x86_64(mir_module, lir_module, &isel);
}
