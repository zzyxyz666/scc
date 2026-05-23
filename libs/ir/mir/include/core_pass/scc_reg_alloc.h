#ifndef __SCC_REG_ALLOC_H__
#define __SCC_REG_ALLOC_H__

#include "../scc_mir_module.h"

typedef enum {
    SCC_REG_ALLOC_OP_ACCESS_READ = 0,
    SCC_REG_ALLOC_OP_ACCESS_WRITE = 1,
    SCC_REG_ALLOC_OP_ACCESS_READWRITE = 2,
} scc_reg_op_access_t;

typedef struct {
    const scc_mir_instr_t *instr;
    int op_idx;
    int op_sub_idx;
} scc_reg_alloc_iter_t;

// 后端回调表 —— 框架通过回调获取/修改指令，不感知具体布局
typedef struct scc_reg_alloc_op {
    // ── 寄存器池 ──
    int (*acquire_reg)(void *ctx);
    void (*release_reg)(void *ctx, int preg);
    void (*mark_reg_used)(void *ctx, int preg);
    void (*clean_mark_regs)(void *ctx);

    // ── 指令信息 ──
    scc_reg_alloc_iter_t iter;
    void (*alloc_iter_begin)(scc_reg_alloc_iter_t *iter);
    cbool (*alloc_iter_next)(scc_reg_alloc_iter_t *iter, int *out_vreg,
                             int *out_size, scc_reg_op_access_t *out_access);
    void (*alloc_iter_replace_preg)(scc_reg_alloc_iter_t *iter, int preg,
                                    int size);
    void (*alloc_iter_replace_slot)(scc_reg_alloc_iter_t *iter, int slot,
                                    int size);
    void (*alloc_iter_end)(scc_reg_alloc_iter_t *iter);

    // 读写属性与隐式寄存器
    void (*get_implicit_regs)(void *ctx, int opcode, const int **out_uses,
                              const int **out_defs);

    // ── 溢出/重载（写入 out 向量） ──
    void (*emit_spill)(void *out, int preg, int slot, int size);
    void (*emit_reload)(void *out, int preg, int slot, int size);
    void (*emit_copy)(void *out, int dst_preg, int src_preg, int size);
} scc_reg_alloc_op_t;

typedef struct scc_reg_alloc_ctx {
    scc_reg_alloc_op_t ops;
    scc_mir_module_t *module;
    scc_mir_func_t *func;
} scc_reg_alloc_ctx_t;

// 通用寄存器分配入口：遍历所有函数/基本块，对每条指令做 vreg → preg 分配
void scc_reg_alloc(scc_reg_alloc_ctx_t *ctx, scc_mir_module_t *module);

#endif /* __SCC_REG_ALLOC_H__ */
