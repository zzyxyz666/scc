#ifndef __SCC_HIR_H__
#define __SCC_HIR_H__

#include "scc_hir_def.h"
#include "scc_hir_prog.h"

void scc_hir_type_init(scc_hir_type_t *in, scc_hir_type_tag_t tag);
void scc_hir_bblock_init(scc_hir_bblock_t *in, const char *label);
void scc_hir_func_init(scc_hir_func_t *in, const char *name);
// node name can be nullptr ptr
void scc_hir_value_init(scc_hir_value_t *in, const char *name,
                        scc_hir_value_tag_t tag);

#endif /* __SCC_HIR_H__ */
