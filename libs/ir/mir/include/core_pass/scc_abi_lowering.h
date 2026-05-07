#ifndef __SCC_ABI_LOWERING_H__
#define __SCC_ABI_LOWERING_H__

#include "../scc_mir_module.h"
#include <scc_lir_module.h>

typedef void (*scc_abi_lower_fn)(void *user_data, const scc_lir_instr_t *instr);
typedef scc_mir_operand_t (*scc_abi_lower_param_fn)(void *userdata,
                                                    const scc_lir_val_t *val);

typedef struct scc_abi_lowering {
    scc_abi_lower_fn lower_call;
    scc_abi_lower_fn lower_ret;
    scc_abi_lower_param_fn lower_param;
    // TODO va_list
    scc_abi_lower_fn lower_va_start;
    scc_abi_lower_fn lower_va_arg;
    scc_abi_lower_fn lower_va_end;
    scc_abi_lower_fn lower_va_copy;
} scc_abi_lowering_t;

#endif /* __SCC_ABI_LOWERING_H__ */
