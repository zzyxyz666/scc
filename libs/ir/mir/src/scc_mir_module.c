#include "scc_mir_module.h"

void scc_mir_module_init(scc_mir_module_t *mir_module) {
    mir_module->instr_size = 0;
    mir_module->cfg_module = (scc_cfg_module_t){0};
    scc_vec_init(mir_module->func_metas);
    scc_vec_init(mir_module->symbol_metas);
}

void scc_mir_module_drop(scc_mir_module_t *mir_module) {
    // FIXME memory leak
    scc_vec_free(mir_module->func_metas);
    scc_vec_free(mir_module->symbol_metas);
}
