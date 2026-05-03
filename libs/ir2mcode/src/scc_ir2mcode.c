#include <scc_ir2mcode.h>
#include <scc_mcode.h>
#include <scc_mir_module.h>

#include <x86/scc_x86_encode.h>
#include <x86/scc_x86_iform.h>
#include <x86/scc_x86_reg.h>

void mir_x86_to_mcode(scc_mcode_t *mcode, const scc_mir_instr_t *ins) {
    // scc_x86_operand_value_t ops[8] = {0};
    // for (int i = 0; i < ins->num_operands; i += 1) {
    // }
    scc_x86_encode_inst(mcode, ins->opcode, (void *)&ins->operands);
}

static void scc_emit_mcode(scc_mcode_t *mcode,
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
                scc_emit_mcode(mcode, ins);
            }
        }
    }
}
