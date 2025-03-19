#include "ir.h"

ir_type_t type_i32 = {
    .tag = IR_TYPE_INT32,
};

ir_node_t node_zero = {
    .tag = IR_NODE_CONST_INT,
    .data.const_int = {
        .val = 0,
    },
};
