#include <scc_ir2mcode.h>

void scc_ir2mcode_init(scc_ir2mcode_ctx_t *ctx, scc_ir_cprog_t *cprog,
                       scc_ir_cprog_ctx_t *ir_ctx, scc_mcode_arch_t arch) {
    ctx->cprog = cprog;
    ctx->ir_ctx = ir_ctx;
    scc_mcode_init(&ctx->mcode, arch);
    sccf_builder_init(&ctx->builder);
}

void scc_ir2amd64(scc_ir2mcode_ctx_t *ctx);
void scc_ir2mcode(scc_ir2mcode_ctx_t *ctx) { scc_ir2amd64(ctx); }
