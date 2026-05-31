#include "scc_mir_module.h"

void scc_mir_module_init(scc_mir_module_t *mir_module) {
    mir_module->instr_size = 0;
    mir_module->cfg_module = (scc_cfg_module_t){0};
    scc_vec_init(mir_module->func_metas);
    scc_vec_init(mir_module->symbol_metas);
}

void scc_mir_module_drop(scc_mir_module_t *mir_module) {
    for (usize i = 0; i < scc_vec_size(mir_module->func_metas); i++) {
        scc_mir_func_meta_t *meta = mir_module->func_metas.data[i];
        scc_vec_free(meta->stack_slots);
        scc_hashtable_drop(&meta->vreg2physic);
        scc_free(meta);
    }
    for (usize i = 0; i < scc_vec_size(mir_module->symbol_metas); i++) {
        scc_mir_symbol_meta_t *meta = mir_module->symbol_metas.data[i];
        usize cfg_idx = i + 1;
        if (cfg_idx < scc_vec_size(mir_module->cfg_module.symbols)) {
            scc_cfg_symbol_t *sym = &mir_module->cfg_module.symbols.data[cfg_idx];
            if (sym->kind == SCC_CFG_SYMBOL_KIND_DATA && meta->data.init_data) {
                scc_free(meta->data.init_data);
            }
        }
        scc_free(meta);
    }
    scc_vec_free(mir_module->func_metas);
    scc_vec_free(mir_module->symbol_metas);
    scc_cfg_module_drop(&mir_module->cfg_module);
}
