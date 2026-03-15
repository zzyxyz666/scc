#include <ir_builtin.h>

scc_ir_type_t scc_ir_builtin_i32 = {
    .tag = SCC_IR_TYPE_I32,
};

scc_ir_node_t scc_ir_builtin_zero = {
    .tag = SCC_IR_NODE_CONST_INT,
    .data.const_int.int_any = {0},
};
