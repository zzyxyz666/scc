#ifndef __SMCC_CC_RISCV32_H__
#define __SMCC_CC_RISCV32_H__

#include <src/assembler/assembler.h>
#include "../../middleend/ir/ir.h"

int gen_rv32_from_ir(ir_prog_t* ir, rv32_prog_t* out_asm);

#endif
