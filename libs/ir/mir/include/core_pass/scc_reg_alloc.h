#ifndef __SCC_REG_ALLOC_H__
#define __SCC_REG_ALLOC_H__

#include "../scc_mir_module.h"

typedef enum {
    SCC_REG_ALLOC_OP_ACCESS_READ = 0,
    SCC_REG_ALLOC_OP_ACCESS_WRITE = 1,
    SCC_REG_ALLOC_OP_ACCESS_READWRITE = 2,
} scc_op_access_t;

typedef struct scc_reg_alloc_op {
    // ---- 指令生成（纯动作，无状态） ----

    // preg → [slot]
    void (*emit_spill)(scc_mir_instr_vec_t *ctx, int preg, int slot);
    // [slot] → preg
    void (*emit_reload)(scc_mir_instr_vec_t *ctx, int preg, int slot);
    // preg → preg
    void (*emit_copy)(scc_mir_instr_vec_t *ctx, int dst_preg, int src_preg,
                      int size);

    // 通用寄存器申请 / 释放
    int (*acquire_reg)(void *ctx);            // 返回一个物理寄存器编号
    void (*release_reg)(void *ctx, int preg); // 归还该寄存器

    // 显式标记某个寄存器已占用 / 未占用（用于隐式寄存器、固定分配等）
    void (*mark_reg_used)(void *ctx, int preg);
    void (*mark_reg_unused)(void *ctx, int preg);

    // ---- 指令信息查询（只读） ----
    scc_op_access_t (*get_operand_access)(void *ctx, int opcode, int op_idx);
    void (*get_implicit_regs)(void *ctx, int opcode, const int **out_uses,
                              const int **out_defs);
} scc_reg_alloc_op_t;

typedef struct scc_reg_alloc_ctx {
    const scc_reg_alloc_op_t *ops;
    scc_mir_func_meta_t *func_meta;
    scc_mir_instr_vec_t *instrs;
} scc_reg_alloc_ctx_t;

void scc_reg_alloc(scc_reg_alloc_ctx_t *ctx, scc_mir_module_t *module);

#endif /* __SCC_REG_ALLOC__ */
