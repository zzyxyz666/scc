#include <scc_mir_module.h>
#include <x86/scc_x86_iform.h>

#include <arch/x86_64_isel.h>
#include <core_pass/scc_prolog_epilog.h>
#include <target/scc_win64.h>

static const int WIN64_DEFAULT_ALIGN = 8;
static const int WIN64_STACK_ALIGN = 16;

static void transit_vreg(scc_mir_func_meta_t *func, scc_mir_operand_t *op) {
    Assert(op->kind == SCC_MIR_OP_VREG);
}

static void frame_alloc_impl(scc_frame_layout_t *ctx,
                             scc_mir_module_t *mir_module,
                             scc_mir_func_t *mir_func) {
    /*
    WIN ABI
    */
    ctx->offset = 8;
    scc_mir_func_meta_t *func_meta = SCC_MIR_FUNC_META(mir_func);
    scc_vec_foreach(mir_func->bblocks, i) {
        scc_cfg_bblock_id_t id = scc_vec_at(mir_func->bblocks, i);
        scc_cfg_bblock_t *bb =
            scc_cfg_module_unsafe_get_bblock(&mir_module->cfg_module, id);
        scc_mir_instr_vec_t *instrs = SCC_MIR_BBLOCK_VALUES(bb);
        scc_vec_foreach(*instrs, j) {
            scc_mir_instr_t *ins = &scc_vec_at(*instrs, j);
            for (int k = 0; k < ins->num_operands; k += 1) {
                scc_mir_operand_t *op = &ins->operands[k];
                if (op->kind == SCC_MIR_OP_VREG) {
                    Panic("vreg not supported in frame layout");
                } else if (op->kind == SCC_MIR_OP_STACK_SLOT) {
                    scc_mir_stack_slot_t *slot =
                        scc_mir_unsafe_slot(mir_func, op->stack_slot);
                    op->kind = SCC_MIR_OP_STACK_OFFSET;
                    if (slot->offset == 0) {
                        // FIXME align
                        ctx->offset += slot->size;
                        slot->offset = ctx->offset;
                    }
                    op->stack_offset = slot->offset;
                }
            }
        }
    }

    // Windows shadow space
    int total_size = ctx->offset + 32; // 加上影子空间
    // 16 字节栈对齐
    ctx->offset =
        (total_size + WIN64_STACK_ALIGN - 1) & ~(WIN64_STACK_ALIGN - 1);
    func_meta->frame_size = ctx->offset;
}

void scc_win_pc_x64_frame_alloc_init(scc_frame_layout_t *ctx) {
    ctx->impl_fn = frame_alloc_impl;
}

/*
windows x86 prolog epilog
https://learn.microsoft.com/zh-cn/cpp/build/prolog-and-epilog?view=msvc-180
*/
static void prologue(void *userdata, const scc_mir_func_t *func) {
    scc_x86_64_isel_t *isel = userdata;
    /*
    mov    [RSP + 8], RCX
    push   R15
    push   R14
    push   R13
    sub    RSP, fixed-allocation-size
    lea    R13, 128[RSP]
    ...
    */
    scc_mir_func_meta_t *meta = SCC_MIR_FUNC_META(func);
    int frame_size = meta->frame_size; // 之前计算好的

    // 1. push rbp
    add_instr_1(isel, SCC_X86_IFORM_PUSH_GPRV_50, reg_operand(SCC_X86_REG_RBP));

    // 2. mov rbp, rsp
    add_instr_2(isel, SCC_X86_IFORM_MOV_GPRV_GPRV_89,
                reg_operand(SCC_X86_REG_RBP), reg_operand(SCC_X86_REG_RSP));

    // 3. sub rsp, frame_size
    if (frame_size > 0) {
        scc_mir_operand_t imm = {.kind = SCC_MIR_OP_IMM, .imm = frame_size};
        add_instr_2(isel, SCC_X86_IFORM_SUB_GPRV_IMMZ,
                    reg_operand(SCC_X86_REG_RSP), imm);
    }
}

static void epilogue(void *userdata, const scc_mir_func_t *func) {
    scc_x86_64_isel_t *isel = userdata;
    /*
    add      RSP, fixed-allocation-size
    pop      R13
    pop      R14
    pop      R15
    ret
    */
    // 1. mov rsp, rbp
    add_instr_2(isel, SCC_X86_IFORM_MOV_GPRV_GPRV_89,
                reg_operand(SCC_X86_REG_RSP), reg_operand(SCC_X86_REG_RBP));

    // 2. pop rbp
    add_instr_1(isel, SCC_X86_IFORM_POP_GPRV_58, reg_operand(SCC_X86_REG_RBP));
}

void scc_win_pc_x64_prolog_epilog_init(scc_prolog_epilog_t *ctx) {
    ctx->prolog = prologue;
    ctx->epilog = epilogue;
}

static void lower_call(void *userdata, const scc_lir_instr_t *instr) {
    scc_x86_64_isel_t *isel = userdata;
    /*
    Windows x64 parameter passing
    https://learn.microsoft.com/zh-cn/cpp/build/x64-calling-convention?view=msvc-180#parameter-passing

    eg.
    func1(int a, int b, int c, int d, int e, int f);
    // a in RCX, b in RDX, c in R8, d in R9, f then e passed on stack

    func2(float a, double b, float c, double d, float e, float f);
    // a in XMM0, b in XMM1, c in XMM2, d in XMM3, f then e passed on stack

    func3(int a, double b, int c, float d, int e, float f);
    // a in RCX, b in XMM1, c in R8, d in XMM3, f then e passed on stack

    func4(__m64 a, __m128 b, struct c, float d, __m128 e, __m128 f);
    // a in RCX, ptr to b in RDX, ptr to c in R8, d in XMM3,
    // ptr to f passed on stack, then ptr to e passed on stack
    */

    for (int i = instr->metadata.call.arg_count - 1; i >= 0; i -= 1) {
        scc_lir_val_t *args = &instr->metadata.call.args[i];
        switch (i) {
        case 0:
            scc_x86_emit_move(isel, reg_operand(SCC_X86_REG_RCX),
                              scc_x86_lir_val_to_mir_op(isel, args), 8);
            break;
        case 1:
            scc_x86_emit_move(isel, reg_operand(SCC_X86_REG_RDX),
                              scc_x86_lir_val_to_mir_op(isel, args), 8);
            break;
        case 2:
            scc_x86_emit_move(isel, reg_operand(SCC_X86_REG_R8),
                              scc_x86_lir_val_to_mir_op(isel, args), 8);
            break;
        case 3:
            scc_x86_emit_move(isel, reg_operand(SCC_X86_REG_R9),
                              scc_x86_lir_val_to_mir_op(isel, args), 8);
            break;
        default:
            // Using stack
            scc_mir_operand_t op = scc_x86_lir_val_to_mir_op(isel, args);
            add_instr_1(isel,
                        op.kind == SCC_MIR_OP_PREG || op.kind == SCC_MIR_OP_VREG
                            ? SCC_X86_IFORM_PUSH_GPRV_50
                            : SCC_X86_IFORM_PUSH_IMMZ,
                        op);
            break;
        }
    }

    emit_call(isel, instr->metadata.call.callee);

    scc_mir_operand_t ret_reg = scc_x86_lir_val_to_mir_op(isel, &instr->to);
    if (ret_reg.kind == SCC_MIR_OP_VREG) {
        scc_x86_emit_move(isel, ret_reg, reg_operand(SCC_X86_REG_RAX), 8);
    } else {
        TODO();
    }
}

static scc_mir_operand_t lower_param(void *userdata, const scc_lir_val_t *val) {
    scc_x86_64_isel_t *isel = userdata;
    Assert(val->kind == SCC_LIR_INSTR_KIND_ARG);
    switch (val->data.arg) {
    case 0:
        return reg_operand(SCC_X86_REG_RCX);
    case 1:
        return reg_operand(SCC_X86_REG_RDX);
    case 2:
        return reg_operand(SCC_X86_REG_R8);
    case 3:
        return reg_operand(SCC_X86_REG_R9);
    default:
        return (scc_mir_operand_t){.kind = SCC_MIR_OP_STACK_SLOT,
                                   .stack_slot = -val->data.arg};
    }
}

static void lower_ret(void *userdata, const scc_lir_instr_t *instr) {
    scc_x86_64_isel_t *isel = userdata;
    scc_lir_val_t ret_val = instr->metadata.ret_val;
    if (ret_val.kind != SCC_LIR_INSTR_KIND_NONE) {
        scc_x86_emit_move(isel, reg_operand(SCC_X86_REG_RAX),
                          scc_x86_lir_val_to_mir_op(isel, &ret_val), 8);
    }
    emit_ret(isel);
}

void scc_win_pc_x64_abi_lowering(scc_abi_lowering_t *abi_lowering) {
    abi_lowering->lower_call = lower_call;
    abi_lowering->lower_ret = lower_ret;
    abi_lowering->lower_param = lower_param;

    abi_lowering->lower_va_start = nullptr;
    abi_lowering->lower_va_arg = nullptr;
    abi_lowering->lower_va_copy = nullptr;
    abi_lowering->lower_va_end = nullptr;
}

static const int reg_pool[] = {
    SCC_X86_REG_R8,  SCC_X86_REG_R9,  SCC_X86_REG_R10, SCC_X86_REG_R11,
    SCC_X86_REG_R12, SCC_X86_REG_R13, SCC_X86_REG_R14, SCC_X86_REG_R15};
static uint32_t reg_mask = 0; // 1 表示已占用

static int acquire_reg(void *ctx) {
    for (int i = 0; i < SCC_ARRLEN(reg_pool); i++)
        if (!(reg_mask & (1u << i))) {
            reg_mask |= (1u << i);
            return reg_pool[i];
        }
    UNREACHABLE(); // 可改为溢出逻辑
}

static void release_reg(void *ctx, int preg) {
    for (int i = 0; i < SCC_ARRLEN(reg_pool); i++)
        if (reg_pool[i] == preg) {
            reg_mask &= ~(1u << i);
            return;
        }
}

static void mark_reg_used(void *ctx, int preg) {
    for (int i = 0; i < SCC_ARRLEN(reg_pool); i++)
        if (reg_pool[i] == preg) {
            reg_mask |= (1u << i);
            return;
        }
}
static void clean_mark_regs(void *ctx) { reg_mask = 0; }

void scc_win_pc_x64_reg_alloc_fill(scc_reg_alloc_op_t *ops) {
    ops->acquire_reg = acquire_reg;
    ops->release_reg = release_reg;
    ops->mark_reg_used = mark_reg_used;
    ops->clean_mark_regs = clean_mark_regs;
}
