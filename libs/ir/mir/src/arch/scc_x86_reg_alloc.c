#include <arch/scc_x86_isel.h>
#include <arch/scc_x86_mir.h>
#include <arch/scc_x86_reg_alloc.h>
#include <x86/scc_x86_iform.h>
#include <x86/scc_x86_reg.h>

/* ========== 指令访问回调 ========== */

static int instr_opcode(const void *instr) {
    return ((const scc_mir_x86_instr_t *)instr)->x86_instr.opcode;
}
static int instr_num_operands(const void *instr) {
    return ((const scc_mir_x86_instr_t *)instr)->x86_instr.num_operands;
}
static bool op_is_vreg(const void *instr, int idx) {
    return scc_x86_op_is_vreg(
        &((const scc_mir_x86_instr_t *)instr)->x86_instr.operands[idx]);
}
static int op_get_vreg(const void *instr, int idx) {
    return scc_x86_op_get_vreg(
        &((const scc_mir_x86_instr_t *)instr)->x86_instr.operands[idx]);
}
static void op_set_preg(void *instr, int idx, int preg) {
    scc_x86_op_set_preg(
        &((scc_mir_x86_instr_t *)instr)->x86_instr.operands[idx],
        (scc_x86_reg_t)preg);
}
static void op_set_slot(void *instr, int idx, int slot) {
    ((scc_mir_x86_instr_t *)instr)->x86_instr.operands[idx] =
        scc_x86_op_slot(slot);
}

/* ========== 伪指令处理 ========== */

static bool is_pseudo(const void *instr) {
    return ((const scc_mir_x86_instr_t *)instr)->x86_instr.opcode < 0;
}

static void handle_pseudo(scc_mir_func_t *func, void *instr, void *out) {
    scc_mir_x86_instr_t *ins = instr;
    scc_mir_x86_instr_vec_t *out_vec = out;
    if (ins->x86_instr.opcode == SCC_MIR_PSEUDO_ALLOCA) {
        // // 指令选择时已分配 slot，直接替换为 slot 操作数
        // if (scc_x86_op_is_vreg(&ins->x86_instr.operands[0])) {
        //     int vreg = scc_x86_op_get_vreg(&ins->x86_instr.operands[0]);
        //     int slot = scc_mir_vreg_map2slot(func, vreg, 8, 8);
        //     ins->x86_instr.operands[0] = scc_x86_op_slot(slot);
        // }
        // scc_vec_push(*out_vec, *ins);
    } else {
        scc_vec_push(*out_vec, *ins);
    }
}

/* ========== Spill / Reload / Copy ========== */

static void emit_spill(void *out, int preg, int slot) {
    scc_mir_x86_instr_vec_t *vec = out;
    scc_mir_x86_instr_t ins = {
        .x86_instr.opcode = SCC_X86_IFORM_MOV_MEMV_GPRV,
        .x86_instr.num_operands = 2,
        .x86_instr.operands = {scc_x86_op_slot(slot), scc_x86_op_preg(preg)}};
    scc_vec_push(*vec, ins);
}

static void emit_reload(void *out, int preg, int slot) {
    scc_mir_x86_instr_vec_t *vec = out;
    scc_mir_x86_instr_t ins = {
        .x86_instr.opcode = SCC_X86_IFORM_MOV_GPRV_MEMV,
        .x86_instr.num_operands = 2,
        .x86_instr.operands = {scc_x86_op_preg(preg), scc_x86_op_slot(slot)}};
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

/* ========== 操作数读写属性 ========== */

static scc_reg_op_access_t get_operand_access(void *ctx, int opcode,
                                              int op_idx) {
    (void)ctx;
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

/* ========== 注册全部 x86 回调 ========== */

void scc_reg_alloc_fill_arch_x86(scc_reg_alloc_op_t *ops) {
    ops->acquire_reg = acquire_reg;
    ops->release_reg = release_reg;
    ops->mark_reg_used = mark_reg_used;
    ops->clean_mark_regs = clean_mark_regs;

    ops->instr_opcode = instr_opcode;
    ops->instr_num_operands = instr_num_operands;
    ops->op_is_vreg = op_is_vreg;
    ops->op_get_vreg = op_get_vreg;
    ops->op_set_preg = op_set_preg;
    ops->op_set_slot = op_set_slot;

    ops->get_operand_access = get_operand_access;
    ops->get_implicit_regs = get_implicit_regs;

    ops->is_pseudo = is_pseudo;
    ops->handle_pseudo = handle_pseudo;

    ops->emit_spill = emit_spill;
    ops->emit_reload = emit_reload;
    ops->emit_copy = emit_copy;
}
