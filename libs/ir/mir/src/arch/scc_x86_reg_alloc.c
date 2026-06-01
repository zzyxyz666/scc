#include <arch/scc_x86_isel.h>
#include <arch/scc_x86_mir.h>
#include <arch/scc_x86_reg_alloc.h>
#include <x86/scc_x86_iform.h>
#include <x86/scc_x86_reg.h>

static void emit_spill(void *out, int preg, int slot, int size) {
    scc_mir_x86_instr_vec_t *vec = out;
    scc_x86_operand_value_t val_slot = scc_x86_op_slot(slot, size);
    scc_x86_operand_value_t val_preg = scc_x86_op_preg(preg, size);
    scc_x86_emit_store_to_vec(vec, val_slot, val_preg);
}

static void emit_reload(void *out, int preg, int slot, int size) {
    scc_mir_x86_instr_vec_t *vec = out;
    scc_x86_operand_value_t val_slot = scc_x86_op_slot(slot, size);
    scc_x86_operand_value_t val_preg = scc_x86_op_preg(preg, size);
    scc_x86_emit_load_to_vec(vec, val_preg, val_slot);
}

static void emit_copy(void *out, int dst_preg, int src_preg, int size) {
    scc_mir_x86_instr_vec_t *vec = out;
    scc_x86_operand_value_t val_dst = scc_x86_op_preg(dst_preg, size);
    scc_x86_operand_value_t val_src = scc_x86_op_preg(src_preg, size);
    scc_x86_emit_move_to_vec(vec, val_dst, val_src);
}

static scc_reg_op_access_t get_operand_access(scc_x86_iform_t opcode,
                                              int op_idx) {
    if (opcode >= 0 && opcode < SCC_X86_IFORM_COUNT) {
        const scc_x86_iform_info_t *info = &scc_x86_iform_table[opcode];
        if (op_idx >= info->num_ops || op_idx < 0)
            return SCC_REG_ALLOC_OP_ACCESS_READWRITE;
        if (info->ops[op_idx].rw[0] == 'r')
            return info->ops[op_idx].rw[1] == 'w'
                       ? SCC_REG_ALLOC_OP_ACCESS_READWRITE
                       : SCC_REG_ALLOC_OP_ACCESS_READ;
        else if (info->ops[op_idx].rw[0] == 'w')
            return SCC_REG_ALLOC_OP_ACCESS_WRITE;
    }
    return SCC_REG_ALLOC_OP_ACCESS_READWRITE;
}

/* ========== 隐式寄存器 ========== */

static void get_implicit_regs(void *ctx, int opcode, const int **uses,
                              const int **defs) {
    (void)ctx;
    static const int empty[] = {-1};
    static const int rax[] = {SCC_X86_REG_RAX, -1};
    static const int rdx[] = {SCC_X86_REG_RDX, -1};
    static const int rax_rdx[] = {SCC_X86_REG_RAX, SCC_X86_REG_RDX, -1};
    static const int cl[] = {SCC_X86_REG_CL, -1};

    switch (opcode) {
    case SCC_X86_IFORM_IDIV_GPRV:
    case SCC_X86_IFORM_DIV_GPRV:
        *uses = rax_rdx;
        *defs = rax_rdx;
        break;
    case SCC_X86_IFORM_CQO:
        *uses = rax;
        *defs = rax_rdx;
        break;
    case SCC_X86_IFORM_SAR_GPRV_CL:
        *uses = cl;
        *defs = empty;
        break;
    default:
        *uses = empty;
        *defs = empty;
        break;
    }
}

/* ========== 默认寄存器池（位掩码策略） ========== */

/*
 * R8/R9 被排除在通用寄存器池之外，因为它们被 Win64 ABI 用作参数传递寄存器
 * （RCX=arg0, RDX=arg1, R8=arg2, R9=arg3）。
 * 如果把它们放在池中，当 lower_call 发出 MOV R8, vreg 时，
 * 分配器可能把 R8 分配给源 vreg，导致冗余的 MOV R8, R8。
 *
 * 可用寄存器: R10, R11, R12, R13, R14, R15
 */
static const int reg_pool[] = {SCC_X86_REG_R10, SCC_X86_REG_R11,
                               SCC_X86_REG_R12, SCC_X86_REG_R13,
                               SCC_X86_REG_R14, SCC_X86_REG_R15};
#define REG_POOL_SIZE ((int)SCC_ARRLEN(reg_pool))
static uint32_t reg_mask = 0;

static int acquire_reg(void *ctx) {
    (void)ctx;
    for (int i = 0; i < REG_POOL_SIZE; i++)
        if (!(reg_mask & (1u << i))) {
            reg_mask |= (1u << i);
            return reg_pool[i];
        }
    UNREACHABLE();
}

static void release_reg(void *ctx, int preg) {
    (void)ctx;
    for (int i = 0; i < REG_POOL_SIZE; i++)
        if (reg_pool[i] == preg) {
            reg_mask &= ~(1u << i);
            return;
        }
}

static void mark_reg_used(void *ctx, int preg) {
    (void)ctx;
    for (int i = 0; i < REG_POOL_SIZE; i++)
        if (reg_pool[i] == preg) {
            reg_mask |= (1u << i);
            return;
        }
}

static void clean_mark_regs(void *ctx) {
    (void)ctx;
    reg_mask = 0;
}

/* ========== 顺序分配策略（光标，永不回收） ========== */

/*
 * 顺序分配策略：按固定顺序分配寄存器（R8 → R9 → ... → R15），
 * 一旦分配就永不回收（release_reg 为空操作）。
 * 当所有 8 个寄存器耗尽后，acquire_reg 返回 -1，
 * 分配器将 vreg 直接替换为栈槽（spill/reload 由内存操作数隐式完成）。
 *
 * 包含 R8/R9 是安全的，因为顺序分配避免了冲突：
 * - 如果 R8 已被分配，参数 MOV R8, vreg 中的 vreg 会分配下一个可用寄存器（如
 * R10）， 然后通过 MOV R8, R10 将值移入 R8。
 * - 如果 R8 尚未分配，参数 MOV R8, vreg 的 vreg 会分配到 R8，
 *   产生 MOV R8, R8（空操作），这在功能上是正确的。
 */
static const int seq_pool[] = {
    SCC_X86_REG_R8,  SCC_X86_REG_R9,  SCC_X86_REG_R10, SCC_X86_REG_R11,
    SCC_X86_REG_R12, SCC_X86_REG_R13, SCC_X86_REG_R14, SCC_X86_REG_R15};
#define SEQ_POOL_SIZE ((int)SCC_ARRLEN(seq_pool))
static int seq_cursor = 0;

static int seq_acquire_reg(void *ctx) {
    (void)ctx;
    if (seq_cursor < SEQ_POOL_SIZE)
        return seq_pool[seq_cursor++];
    return -1; /* 寄存器耗尽 */
}

static void seq_release_reg(void *ctx, int preg) {
    (void)ctx;
    (void)preg;
    /* 永不回收：释放为空操作 */
}

static void seq_mark_reg_used(void *ctx, int preg) {
    (void)ctx;
    for (int i = seq_cursor; i < SEQ_POOL_SIZE; i++)
        if (seq_pool[i] == preg) {
            /* 将光标移到该寄存器之后（燃烧） */
            if (i + 1 > seq_cursor)
                seq_cursor = i + 1;
            return;
        }
}

static void seq_clean_mark_regs(void *ctx) {
    (void)ctx;
    seq_cursor = 0;
}

/* ========== 指令迭代器（两种策略共享） ========== */

static void x86_alloc_iter_begin(scc_reg_alloc_iter_t *iter) {
    iter->op_idx = 0;
    iter->op_sub_idx = 0;
}

static cbool x86_alloc_iter_next(scc_reg_alloc_iter_t *iter, int *out_vreg,
                                 int *out_size_bits,
                                 scc_reg_op_access_t *out_access) {
    const scc_mir_x86_instr_t *ins = (const scc_mir_x86_instr_t *)iter->instr;
    scc_x86_iform_t opcode = ins->x86_instr.opcode;
    int num_ops = ins->x86_instr.num_operands;

    while (iter->op_idx < num_ops) {
        const scc_x86_operand_value_t *op =
            &ins->x86_instr.operands[iter->op_idx];
        scc_reg_op_access_t base_access =
            get_operand_access(opcode, iter->op_idx);

        *out_size_bits = op->size_bits;
        if (op->kind == SCC_X86_OPR_REG) {
            if (iter->op_sub_idx == 0 && scc_x86_op_is_vreg(op)) {
                *out_vreg = scc_x86_op_get_vreg(op);
                *out_access = base_access;
                iter->op_sub_idx++;
                return true;
            }
            iter->op_idx++;
            iter->op_sub_idx = 0;
            continue;
        } else if (op->kind == SCC_X86_OPR_MEM) {
            const scc_x86_mem_t *mem = &op->mem;
            *out_size_bits = 64;
            // 子索引 0: 基址寄存器
            if (iter->op_sub_idx == 0) {
                if (mem->base != SCC_X86_REG_INVALID &&
                    scc_x86_reg_is_vreg(mem->base)) {
                    *out_vreg = scc_x86_reg_get_vreg(mem->base);
                    *out_access =
                        SCC_REG_ALLOC_OP_ACCESS_READ; // 地址寄存器只读
                    iter->op_sub_idx++;
                    return true;
                }
                iter->op_sub_idx++;
            }
            // 子索引 1: 索引寄存器
            if (iter->op_sub_idx == 1) {
                if (mem->index != SCC_X86_REG_INVALID &&
                    scc_x86_reg_is_vreg(mem->index)) {
                    *out_vreg = scc_x86_reg_get_vreg(mem->index);
                    *out_access = SCC_REG_ALLOC_OP_ACCESS_READ;
                    iter->op_sub_idx++;
                    return true;
                }
                iter->op_sub_idx++;
            }
            // 没有更多子部分
            iter->op_idx++;
            iter->op_sub_idx = 0;
            continue;
        }

        // 其他操作数类型（立即数、slot 等）直接跳过
        iter->op_idx++;
        iter->op_sub_idx = 0;
    }
    return false;
}

static void x86_alloc_iter_replace_preg(scc_reg_alloc_iter_t *iter, int preg,
                                        int size) {
    (void)size;
    scc_mir_x86_instr_t *ins = (scc_mir_x86_instr_t *)iter->instr;
    int op_idx = iter->op_idx;
    int sub_idx = iter->op_sub_idx;

    if (op_idx >= ins->x86_instr.num_operands)
        return;

    scc_x86_operand_value_t *op = &ins->x86_instr.operands[op_idx];

    if (op->kind == SCC_X86_OPR_REG) {
        // 普通寄存器操作数
        scc_x86_op_set_preg(op, (scc_x86_reg_t)preg);
    } else if (op->kind == SCC_X86_OPR_MEM) {
        scc_x86_mem_t *mem = &op->mem;
        if (sub_idx == 1) {
            // 基址寄存器
            mem->base = (scc_x86_reg_t)preg;
        } else if (sub_idx == 2) {
            // 索引寄存器
            mem->index = (scc_x86_reg_t)preg;
        }
    }
}

static void x86_alloc_iter_replace_slot(scc_reg_alloc_iter_t *iter, int slot,
                                        int size) {
    scc_mir_x86_instr_t *ins = (scc_mir_x86_instr_t *)iter->instr;
    int op_idx = iter->op_idx;
    if (op_idx < ins->x86_instr.num_operands && iter->op_sub_idx == 0) {
        ins->x86_instr.operands[op_idx] = scc_x86_op_slot(slot, size);
    } else {
        Panic("x86_alloc_iter_replace_slot: invalid op_idx");
    }
}

static void x86_alloc_iter_end(scc_reg_alloc_iter_t *iter) {
    (void)iter; // 无需清理
}

/* ========== 回调表填充 ========== */

void scc_reg_alloc_fill_arch_x86(scc_reg_alloc_op_t *ops) {
    ops->acquire_reg = acquire_reg;
    ops->release_reg = release_reg;
    ops->mark_reg_used = mark_reg_used;
    ops->clean_mark_regs = clean_mark_regs;

    ops->alloc_iter_begin = x86_alloc_iter_begin;
    ops->alloc_iter_next = x86_alloc_iter_next;
    ops->alloc_iter_replace_preg = x86_alloc_iter_replace_preg;
    ops->alloc_iter_replace_slot = x86_alloc_iter_replace_slot;
    ops->alloc_iter_end = x86_alloc_iter_end;
    ops->get_implicit_regs = get_implicit_regs;

    ops->emit_spill = emit_spill;
    ops->emit_reload = emit_reload;
    ops->emit_copy = emit_copy;
}

void scc_reg_alloc_fill_seq_x86(scc_reg_alloc_op_t *ops) {
    ops->acquire_reg = seq_acquire_reg;
    ops->release_reg = seq_release_reg;
    ops->mark_reg_used = seq_mark_reg_used;
    ops->clean_mark_regs = seq_clean_mark_regs;

    ops->alloc_iter_begin = x86_alloc_iter_begin;
    ops->alloc_iter_next = x86_alloc_iter_next;
    ops->alloc_iter_replace_preg = x86_alloc_iter_replace_preg;
    ops->alloc_iter_replace_slot = x86_alloc_iter_replace_slot;
    ops->alloc_iter_end = x86_alloc_iter_end;
    ops->get_implicit_regs = get_implicit_regs;

    ops->emit_spill = emit_spill;
    ops->emit_reload = emit_reload;
    ops->emit_copy = emit_copy;
}
