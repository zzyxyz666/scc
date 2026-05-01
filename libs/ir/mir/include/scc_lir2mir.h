#ifndef __SCC_LIR2MIR_H__
#define __SCC_LIR2MIR_H__

#include "scc_mir_module.h"
#include <scc_lir_module.h>

void scc_lir2mir(scc_mir_module_t *mir_module,
                 const scc_lir_module_t *lir_module);

// TODO
void scc_mir_pass(scc_mir_module_t *mir_module);

#endif /* __SCC_LIR2MIR_H__ */
