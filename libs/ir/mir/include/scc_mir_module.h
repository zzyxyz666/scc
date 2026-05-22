#ifndef __SCC_MIR_MODULE_H__
#define __SCC_MIR_MODULE_H__

#include "scc_mir.h"
#include <scc_lir_module.h>

typedef SCC_VEC(char) scc_mir_instr_vec_t;
typedef scc_lir_symbol_meta_t scc_mir_symbol_meta_t;
#define SCC_MIR_SYMBOL_META(symbol) ((scc_mir_symbol_meta_t *)(symbol)->meta)
typedef scc_lir_symbol_meta_vec_t scc_mir_symbol_meta_vec_t;

typedef SCC_VEC(scc_mir_func_meta_t *) scc_mir_func_meta_vec_t;
typedef struct scc_mir_module {
    usize instr_size;
    scc_cfg_module_t cfg_module;
    scc_mir_func_meta_vec_t func_metas;
    scc_mir_symbol_meta_vec_t symbol_metas;
} scc_mir_module_t;

void scc_mir_module_init(scc_mir_module_t *mir_module);
void scc_mir_module_drop(scc_mir_module_t *mir_module);

#endif /* __SCC_MIR_MODULE_H__ */
