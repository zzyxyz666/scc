#ifndef __SCC_IR_DUMP_H__
#define __SCC_IR_DUMP_H__

#include "ir_def.h"

typedef struct {

} scc_ir_dump_ctx_t;

void scc_ir_type_dump(scc_ir_dump_ctx_t *ctx, const scc_ir_type_t *in);
void scc_ir_bblock_dump(scc_ir_dump_ctx_t *ctx, const scc_ir_bblock_t *in);
void scc_ir_func_dump(scc_ir_dump_ctx_t *ctx, const scc_ir_func_t *in);
void scc_ir_node_dump(scc_ir_dump_ctx_t *ctx, scc_ir_node_t *in);
void scc_ir_cprog_dump(scc_ir_dump_ctx_t *ctx, ir_cprog_t *in);

#endif /* __SCC_IR_DUMP_H__ */
