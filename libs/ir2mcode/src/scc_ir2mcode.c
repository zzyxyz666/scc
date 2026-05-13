#include <scc_ir2mcode.h>
#include <scc_mcode.h>
#include <scc_mir_module.h>

#include <x86/scc_x86_encode.h>
#include <x86/scc_x86_iform.h>
#include <x86/scc_x86_reg.h>

void mir_x86_to_mcode(scc_mcode_t *mcode, const scc_mir_instr_t *ins) {
    scc_x86_operand_value_t ops[8] = {0};
    for (int i = 0; i < ins->num_operands; i += 1) {
        switch (ins->operands[i].kind) {
        case SCC_MIR_OP_VREG:
            Panic("can't convert vreg to mcode");
            break;
        case SCC_MIR_OP_PREG:
            ops[i].kind = SCC_X86_OPR_REG;
            ops[i].reg = ins->operands[i].preg;
            break;
        case SCC_MIR_OP_STACK_SLOT:
            Panic("can't convert mem to mcode");
            break;
        case SCC_MIR_OP_STACK_OFFSET:
            // TODO
            ops[i].kind = SCC_X86_OPR_MEM;
            ops[i].mem.base = SCC_X86_REG_RSP;
            ops[i].mem.index = SCC_X86_REG_INVALID;
            ops[i].mem.scale = 1;
            ops[i].mem.disp = -ins->operands[i].stack_offset; // 注意符号
            break;
        case SCC_MIR_OP_IMM:
            ops[i].kind = SCC_X86_OPR_IMM;
            ops[i].imm = ins->operands[i].imm;
            break;
        case SCC_MIR_OP_SYMBOL:
        case SCC_MIR_OP_BLOCK:
            ops[i].kind = SCC_X86_OPR_RELBR;
            ops[i].imm = 0;
            break;
        default:
            Panic("unsupported operand kind");
        };
    }
    scc_x86_encode_inst(mcode, ins->opcode, ops);
}

void scc_ir2mcode_emit_instr(scc_mcode_t *mcode,
                             const scc_mir_instr_t *mir_instr) {
    // TODO
    mir_x86_to_mcode(mcode, mir_instr);
}

void scc_ir2mcode(scc_mcode_t *mcode, const scc_mir_module_t *mir_module) {
    scc_vec_foreach(mir_module->cfg_module.funcs, i) {
        if (i == 0)
            continue;
        scc_mir_func_t *func = &scc_vec_at(mir_module->cfg_module.funcs, i);
        scc_vec_foreach(func->bblocks, i) {
            scc_cfg_bblock_id_t id = scc_vec_at(func->bblocks, i);
            const scc_cfg_bblock_t *bb =
                scc_cfg_module_unsafe_get_bblock(&mir_module->cfg_module, id);
            scc_mir_instr_vec_t *instrs = SCC_MIR_BBLOCK_VALUES(bb);
            scc_vec_foreach(*instrs, i) {
                const scc_mir_instr_t *ins = &scc_vec_at(*instrs, i);
                scc_ir2mcode_emit_instr(mcode, ins);
            }
        }
    }
}
