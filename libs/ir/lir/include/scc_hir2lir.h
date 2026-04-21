#ifndef __SCC_IR2LIR_H__
#define __SCC_IR2LIR_H__

#include "scc_lir.h"
#include "scc_lir_module.h"
#include <scc_hir.h>

void scc_hir2lir(scc_lir_module_t *module, const scc_hir_cprog_t *cprog);

#endif /* __SCC_IR2LIR_H__ */
