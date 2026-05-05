#ifndef __SCC_IR2SCCF_H__
#define __SCC_IR2SCCF_H__

#include "scc_ir2mcode.h"
#include <scc_mir_module.h>
#include <sccf_builder.h>

// FIXME target choice
void scc_ir2sccf(sccf_builder_t *builder, scc_mir_module_t *mir_module);

#endif /* __SCC_IR2SCCF_H__ */
