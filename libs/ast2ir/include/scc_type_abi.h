#ifndef __SCC_TYPE_ABI_H__
#define __SCC_TYPE_ABI_H__

#include <ast_def.h>
#include <ir_def.h>

typedef struct {
    scc_ast_builtin_type_t ast_type;
    scc_ir_type_tag_t ir_type;
    usize size;
    usize alignment;
} scc_type_abi_t;

#endif /* __SCC_TYPE_ABI_H__ */
