#include <scc_ir2mcode.h>
#include <scc_mcode.h>
#include <scc_mir_module.h>

#include <arch/scc_x86_mir.h>
#include <x86/scc_x86_encode.h>
#include <x86/scc_x86_iform.h>
#include <x86/scc_x86_reg.h>

void mir_x86_to_mcode(scc_mcode_t *mcode, const scc_mir_x86_instr_t *_ins) {
    scc_x86_instr_t *ins = (void *)_ins;
    if (ins->opcode < 0 || ins->opcode >= SCC_X86_IFORM_COUNT) {
        return;
    }
    scc_x86_operand_value_t ops[8] = {0};
    for (int i = 0; i < ins->num_operands; i++) {
        if (scc_x86_op_is_vreg(&ins->operands[i]))
            Panic("can't convert vreg to mcode");
        if (scc_x86_op_is_slot(&ins->operands[i]))
            Panic("can't convert unresolved slot to mcode");
        ops[i] = ins->operands[i];
    }
    scc_x86_encode_inst(mcode, ins->opcode, ops);
}

void scc_ir2mcode_emit_instr(scc_mcode_t *mcode,
                             const scc_mir_instr_t *mir_instr) {
    mir_x86_to_mcode(mcode, (const scc_mir_x86_instr_t *)mir_instr);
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
            const scc_mir_x86_instr_vec_t *instrs =
                SCC_MIR_BBLOCK_VALUES_PTR(bb);
            scc_vec_foreach(*instrs, i) {
                const scc_mir_instr_t *ins =
                    scc_vec_sized_at_ptr(*instrs, mir_module->instr_size, i);
                scc_ir2mcode_emit_instr(mcode, ins);
            }
        }
    }
}
