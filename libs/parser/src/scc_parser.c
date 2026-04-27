#include <parser_utils.h>
#include <scc_parser.h>

static void dummy_sema_callback(void *context, scc_ast_node_kind_t node_type,
                                void *node) {
    (void)context;
    (void)node_type;
    (void)node;
    return;
}

static const scc_ast_qual_type_t *dummy_got_type_callback(void *context,
                                                          const char *name) {
    (void)context;
    (void)name;
    return nullptr;
}

#define ASSIGN_PTR_OR_DEFAULT(assigned_val, value, default)                    \
    assigned_val = value ? value : default

void scc_parser_init(scc_parser_t *parser, scc_lexer_tok_ring_t *tok_ring,
                     scc_ast_ctx_t *ast_ctx, scc_sema_ctx_t *callbacks) {
    Assert(parser != nullptr && tok_ring != nullptr);
    Assert(ast_ctx != nullptr);
    parser->ast_ctx = ast_ctx;

    parser->ring = tok_ring;
    parser->errcode = 0;
    parser->translation_unit = nullptr;
    if (callbacks) {
        ASSIGN_PTR_OR_DEFAULT(parser->sema_callbacks.on_decl,
                              callbacks->on_decl, dummy_sema_callback);
        ASSIGN_PTR_OR_DEFAULT(parser->sema_callbacks.on_stmt,
                              callbacks->on_stmt, dummy_sema_callback);
        ASSIGN_PTR_OR_DEFAULT(parser->sema_callbacks.on_expr,
                              callbacks->on_expr, dummy_sema_callback);
        ASSIGN_PTR_OR_DEFAULT(parser->sema_callbacks.on_type,
                              callbacks->on_type, dummy_sema_callback);
        ASSIGN_PTR_OR_DEFAULT(parser->sema_callbacks.got_type,
                              callbacks->got_type, dummy_got_type_callback);
        parser->sema_callbacks.context = callbacks->context;
    } else {
        parser->sema_callbacks.on_decl = dummy_sema_callback;
        parser->sema_callbacks.on_stmt = dummy_sema_callback;
        parser->sema_callbacks.on_expr = dummy_sema_callback;
        parser->sema_callbacks.on_type = dummy_sema_callback;
        parser->sema_callbacks.got_type = dummy_got_type_callback;
        parser->sema_callbacks.context = nullptr;
    }
}

void scc_parser_drop(scc_parser_t *parser) {
    // TODO: 释放 AST 内存
    scc_ring_free(*parser->ring);
    scc_sema_drop(&parser->sema_callbacks);
}

scc_ast_translation_unit_t *scc_parse_translation_unit(scc_parser_t *parser) {
    scc_ast_translation_unit_t *unit =
        scc_malloc(sizeof(scc_ast_translation_unit_t));
    if (!unit)
        return nullptr;
    unit->base.type = SCC_AST_TRANSLATION_UNIT;
    scc_vec_init(unit->declarations);

    /**
     * Program := (Declaration | Definition)*
     * same as
     * Program := Declaration* Definition*
     */
    while (1) {
        scc_ast_decl_t *decl = scc_parse_declaration(parser);
        if (decl != nullptr) {
            scc_vec_push(unit->declarations, decl);
        } else {
            break;
        }
        if (parser->errcode != 0) { // FIXME errcode
            SCC_ERROR(scc_parser_got_current_pos(parser), "parser error: %d",
                      parser->errcode);
            break;
        }
        const scc_lexer_tok_t *tok = scc_parser_peek(parser);
        if (tok == nullptr || tok->type == SCC_TOK_EOF) {
            break;
        }
    }

    if (parser->errcode) {
        // TODO: 清理
        SCC_ERROR(scc_parser_got_current_pos(parser), "parser error: %d",
                  parser->errcode);
        scc_free(unit);
        return nullptr;
    }

    Assert(unit->base.type == SCC_AST_TRANSLATION_UNIT);
    return unit;
}
