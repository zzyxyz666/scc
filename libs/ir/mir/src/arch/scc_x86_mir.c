#include <arch/scc_x86_mir.h>

void scc_x86_emit_move_to_vec(scc_mir_x86_instr_vec_t *vec,
                              scc_x86_operand_value_t dst,
                              scc_x86_operand_value_t src) {
    if (dst.size != src.size) {
        LOG_WARN("Mismatched register sizes for move %d != %d", dst.size,
                 src.size);
    }
    Assert(dst.kind == SCC_X86_OPR_REG);
    scc_mir_x86_instr_t ins;
    if (src.kind == SCC_X86_OPR_REG) {
        scc_mir_x86_instr_2(&ins, scc_mir_x86_mov_reg_reg(dst, src), dst, src,
                            scc_pos_create());
    } else if (src.kind == SCC_X86_OPR_IMM) {
        scc_mir_x86_instr_2(&ins, scc_mir_x86_mov_reg_imm(dst, src), dst, src,
                            scc_pos_create());
    } else if (src.kind == SCC_X86_OPR_MEM ||
               (src.kind == SCC_X86_OPR_RELOC &&
                src.reloc.target == SCC_X86_RELOC_TARGET_SYMBOL)) {
        scc_mir_x86_instr_2(&ins, SCC_X86_IFORM_LEA_GPRV_AGEN, dst, src,
                            scc_pos_create());
    } else {
        Panic("emit_move: unsupported src kind %d", src.kind);
    }
    scc_vec_push(*vec, ins);
}

void scc_x86_emit_load_to_vec(scc_mir_x86_instr_vec_t *vec,
                              scc_x86_operand_value_t dst,
                              scc_x86_operand_value_t src_addr) {
    if (dst.size != src_addr.size) {
        LOG_WARN("Mismatched sizes for load %d != %d", dst.size, src_addr.size);
    }
    Assert(dst.kind == SCC_X86_OPR_REG);
    scc_x86_operand_value_t mem_op;
    if (src_addr.kind == SCC_X86_OPR_REG) {
        mem_op = (scc_x86_operand_value_t){
            .kind = SCC_X86_OPR_MEM,
            .mem =
                {
                    .base = src_addr.reg,
                    .index = SCC_X86_REG_INVALID,
                    .scale = 1,
                    .disp.displacement = 0,
                    .disp.displacement_bits = src_addr.size * 8,
                },
            .size = src_addr.size,
        };
    } else if (src_addr.kind == SCC_X86_OPR_MEM) {
        mem_op = src_addr;
    } else {
        Panic("emit_load: src must be REG or MEM");
    }
    scc_mir_x86_instr_t ins;
    scc_mir_x86_instr_2(&ins, scc_mir_x86_mov_reg_mem(dst, mem_op), dst, mem_op,
                        scc_pos_create());
    scc_vec_push(*vec, ins);
}

void scc_x86_emit_store_to_vec(scc_mir_x86_instr_vec_t *vec,
                               scc_x86_operand_value_t dst_addr,
                               scc_x86_operand_value_t src) {
    if (dst_addr.size != src.size) {
        LOG_WARN("Mismatched sizes for store %d != %d", dst_addr.size,
                 src.size);
    }
    Assert(src.kind == SCC_X86_OPR_REG);
    scc_x86_operand_value_t mem_op;
    if (dst_addr.kind == SCC_X86_OPR_REG) {
        mem_op = (scc_x86_operand_value_t){
            .kind = SCC_X86_OPR_MEM,
            .mem =
                {
                    .base = dst_addr.reg,
                    .index = SCC_X86_REG_INVALID,
                    .scale = 1,
                    .disp.displacement = 0,
                    .disp.displacement_bits = dst_addr.size * 8,
                },
            .size = dst_addr.size,
        };
    } else if (dst_addr.kind == SCC_X86_OPR_MEM) {
        mem_op = dst_addr;
    } else {
        Panic("emit_store: dst_addr must be REG or MEM");
    }
    scc_mir_x86_instr_t ins;
    scc_mir_x86_instr_2(&ins, scc_mir_x86_mov_mem_reg(mem_op, src), mem_op, src,
                        scc_pos_create());
    scc_vec_push(*vec, ins);
}