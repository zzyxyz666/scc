/**
 * @file ast_dump.h
 * @brief AST dump 工具，支持多种输出格式（插件化设计）
 */

#ifndef __SCC_AST_DUMP_H__
#define __SCC_AST_DUMP_H__

#include "scc_ast_def.h"
#include <scc_tree_dump.h>

/**
 * @brief 以指定格式 dump AST
 *
 * @param node AST 节点（可以是任意类型的节点）
 * @param ctx dump 上下文
 */
void scc_ast_dump_node(scc_tree_dump_t *ctx, const scc_ast_node_t *node);

#endif /* __SCC_AST_DUMP_H__ */
