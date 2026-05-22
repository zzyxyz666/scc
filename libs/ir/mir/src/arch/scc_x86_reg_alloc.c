#include <arch/scc_x86_isel.h>
#include <arch/scc_x86_mir.h>
#include <arch/scc_x86_reg_alloc.h>
#include <x86/scc_x86_iform.h>
#include <x86/scc_x86_reg.h>

static void emit_spill(void *out, int preg, int slot, int size) {
    scc_mir_x86_instr_vec_t *vec = out;
    scc_x86_operand_value_t val_slot = scc_x86_op_slot(slot);
    scc_x86_operand_value_t val_preg = scc_x86_op_preg(preg);
    val_slot.size = size;
    val_preg.size = size;
    scc_mir_x86_instr_t ins = {
        .x86_instr.opcode = SCC_X86_IFORM_MOV_MEMV_GPRV,
        .x86_instr.num_operands = 2,
        .x86_instr.operands = {val_slot, val_preg},
    };
    scc_vec_push(*vec, ins);
}

static void emit_reload(void *out, int preg, int slot, int size) {
    scc_x86_operand_value_t val_slot = scc_x86_op_slot(slot);
    scc_x86_operand_value_t val_preg = scc_x86_op_preg(preg);
    val_slot.size = size;
    val_preg.size = size;
    scc_mir_x86_instr_vec_t *vec = out;
    scc_mir_x86_instr_t ins = {.x86_instr.opcode = SCC_X86_IFORM_MOV_GPRV_MEMV,
                               .x86_instr.num_operands = 2,
                               .x86_instr.operands = {val_preg, val_slot}};
    scc_vec_push(*vec, ins);
}

static void emit_copy(void *out, int dst_preg, int src_preg, int size) {
    (void)size;
    scc_mir_x86_instr_vec_t *vec = out;
    scc_mir_x86_instr_t ins = {
        .x86_instr.opcode = SCC_X86_IFORM_MOV_GPRV_GPRV_8B,
        .x86_instr.num_operands = 2,
        .x86_instr.operands = {scc_x86_op_preg(dst_preg),
                               scc_x86_op_preg(src_preg)}};
    scc_vec_push(*vec, ins);
}

static scc_reg_op_access_t get_operand_access(int opcode, int op_idx) {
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

/* ========== 寄存器池 ========== */

static const int reg_pool[] = {
    SCC_X86_REG_R8,  SCC_X86_REG_R9,  SCC_X86_REG_R10, SCC_X86_REG_R11,
    SCC_X86_REG_R12, SCC_X86_REG_R13, SCC_X86_REG_R14, SCC_X86_REG_R15};
static uint32_t reg_mask = 0;

static int acquire_reg(void *ctx) {
    (void)ctx;
    for (int i = 0; i < SCC_ARRLEN(reg_pool); i++)
        if (!(reg_mask & (1u << i))) {
            reg_mask |= (1u << i);
            return reg_pool[i];
        }
    UNREACHABLE();
}

static void release_reg(void *ctx, int preg) {
    (void)ctx;
    for (int i = 0; i < SCC_ARRLEN(reg_pool); i++)
        if (reg_pool[i] == preg) {
            reg_mask &= ~(1u << i);
            return;
        }
}

static void mark_reg_used(void *ctx, int preg) {
    (void)ctx;
    for (int i = 0; i < SCC_ARRLEN(reg_pool); i++)
        if (reg_pool[i] == preg) {
            reg_mask |= (1u << i);
            return;
        }
}

static void clean_mark_regs(void *ctx) {
    (void)ctx;
    reg_mask = 0;
}

static void x86_alloc_iter_begin(scc_reg_alloc_iter_t *iter) {
    iter->op_idx = 0;
    iter->op_sub_idx = 0;
}

static cbool x86_alloc_iter_next(scc_reg_alloc_iter_t *iter, int *out_vreg,
                                 int *out_size,
                                 scc_reg_op_access_t *out_access) {
    const scc_mir_x86_instr_t *ins = (const scc_mir_x86_instr_t *)iter->instr;
    int opcode = ins->x86_instr.opcode;
    int num_ops = ins->x86_instr.num_operands;

    while (iter->op_idx < num_ops) {
        const scc_x86_operand_value_t *op =
            &ins->x86_instr.operands[iter->op_idx];
        scc_reg_op_access_t base_access =
            get_operand_access(opcode, iter->op_idx);

        *out_size = op->size;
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

static void x86_alloc_iter_replace_preg(scc_reg_alloc_iter_t *iter, int preg) {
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

static void x86_alloc_iter_replace_slot(scc_reg_alloc_iter_t *iter, int slot) {
    scc_mir_x86_instr_t *ins = (scc_mir_x86_instr_t *)iter->instr;
    int op_idx = iter->op_idx;
    if (op_idx < ins->x86_instr.num_operands && iter->op_sub_idx == 0) {
        ins->x86_instr.operands[op_idx] = scc_x86_op_slot(slot);
    } else {
        Panic("x86_alloc_iter_replace_slot: invalid op_idx");
    }
}

static void x86_alloc_iter_end(scc_reg_alloc_iter_t *iter) {
    (void)iter; // 无需清理
}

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
