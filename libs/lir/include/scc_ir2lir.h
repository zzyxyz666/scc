#ifndef __SCC_IR2LIR_H__
#define __SCC_IR2LIR_H__

#include "scc_lir.h"
#include "scc_lir_builder.h"
#include "scc_lir_module.h"
#include <scc_ir.h>

scc_lir_module_t *scc_ir2lir(scc_lir_builder_t *builder,
                             const scc_ir_cprog_t *cprog);

#endif /* __SCC_IR2LIR_H__ */
