#ifndef __SCC_HIR_DUMP_H__
#define __SCC_HIR_DUMP_H__

#include "scc_hir_prog.h"
#include <scc_tree_dump.h>

typedef struct {
    scc_hir_cprog_t *cprog;
    scc_tree_dump_t *dump_ctx;
} scc_hir_dump_t;

void scc_hir_dump_init(scc_hir_dump_t *ctx, scc_tree_dump_t *tree_dump,
                       scc_hir_cprog_t *cprog);
void scc_hir_dump_cprog_linear(scc_hir_dump_t *ctx);

#endif /* __SCC_HIR_DUMP_H__ */
