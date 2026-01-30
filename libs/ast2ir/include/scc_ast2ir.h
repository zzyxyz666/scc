#ifndef __SCC_AST2IR_H__
#define __SCC_AST2IR_H__

#include <lexer_token.h>
#include <scc_ast.h>
#include <scc_ir.h>

void scc_ast2ir(scc_ast_translation_unit_t *tu, scc_ir_builder_t *builder);

#endif /* __SCC_AST2IR_H__ */
