#ifndef __SCC_AST2IR_H__
#define __SCC_AST2IR_H__

#include "scc_type_abi.h"
#include <scc_ast.h>
#include <scc_ir.h>

void scc_ast2ir_translation_unit(scc_ir_builder_t *builder,
                                 scc_ast_translation_unit_t *tu,
                                 const scc_type_abi_t *abi);

#endif /* __SCC_AST2IR_H__ */
