/*
A.2.3 Statements

(6.8)
    statement:
        labeled-statement
        compound-statement
        expression-statement
        selection-statement
        iteration-statement
        jump-statement
(6.8.1)
    labeled-statement:
        identifier : statement
        case constant-expression : statement
        default : statement
(6.8.2)
    compound-statement:
        { block-item-list(opt) }
(6.8.2)
    block-item-list:
        block-item
        block-item-list block-item
(6.8.2)
    block-item:
        declaration
        statement
(6.8.3)
    expression-statement:
        expression(opt) ;
(6.8.4)
    selection-statement:
        if ( expression ) statement
        if ( expression ) statement else statement
        switch ( expression ) statement
(6.8.5)
    iteration-statement:
        while ( expression ) statement
        do statement while ( expression );
        for ( expression(opt) ; expression(opt) ; expression(opt) ) statement
        for ( declaration expression(opt) ; expression(opt) ) statement
(6.8.6)
    jump-statement:
        goto identifier ;
        continue ;
        break ;
        return expression(opt) ;
*/
#include <scc_parser_log.h>

#include <parser_utils.h>
#include <scc_ast_utils.h>
#include <scc_parser.h>

static inline scc_ast_expr_t *ast_parse_paren_expression(scc_parser_t *parser) {
    LOG_TRACE("ast_parse_paren_expression()");
    if (!scc_parser_consume_if(parser, SCC_TOK_L_PAREN)) {
        SCC_ERROR(scc_parser_got_current_pos(parser),
                  "Expected '(' before like `( expression )` .");
    }

    scc_ast_expr_t *ret = scc_parse_expression(parser);

    if (!scc_parser_consume_if(parser, SCC_TOK_R_PAREN)) {
        SCC_ERROR(scc_parser_got_current_pos(parser),
                  "Expected ')' before like `( expression )` .");
    }
    return ret;
}

static scc_ast_stmt_t *parse_label_statement(scc_parser_t *parser,
                                             scc_pos_t pos) {
    LOG_TRACE("parse_label_statement()");
    scc_lexer_tok_t tok = {0};
    if (!scc_parser_next_consume(parser, &tok)) {
        return nullptr;
    }

    if (!scc_parser_consume_if(parser, SCC_TOK_COLON)) {
        SCC_ERROR(scc_parser_got_current_pos(parser),
                  "Expected identifier before like `identifier : statement` .");
    }

    scc_ast_stmt_t *statement = scc_parse_statement(parser);
    if (statement == nullptr) {
        Panic("expect stmt");
    }

    scc_ast_stmt_t *stmt = SCC_AST_ALLOC_STMT(parser->ast_module);
    Assert(stmt != nullptr);
    scc_ast_stmt_label_init(
        stmt,
        scc_ast_module_intern(parser->ast_module, scc_str_as_cstr(&tok.lexeme)),
        statement, pos);
    return stmt;
}

static scc_ast_stmt_t *parse_case_statement(scc_parser_t *parser,
                                            scc_pos_t pos) {
    LOG_TRACE("parse_case_statement()");
    if (!scc_parser_consume_if(parser, SCC_TOK_CASE)) {
        return nullptr;
    }

    scc_ast_expr_t *expr = nullptr;
    expr = scc_parser_constant_expression(parser);
    if (expr == nullptr) {
        SCC_ERROR(scc_parser_got_current_pos(parser),
                  "Expected constant expression after case.");
        return nullptr;
    }

    if (!scc_parser_consume_if(parser, SCC_TOK_COLON)) {
        SCC_ERROR(scc_parser_got_current_pos(parser),
                  "Expected `:` after case.");
        return nullptr;
    }

    scc_ast_stmt_t *statement = scc_parse_statement(parser);
    if (statement == nullptr) {
        Panic("expect stmt");
    }

    scc_ast_stmt_t *stmt = SCC_AST_ALLOC_STMT(parser->ast_module);
    scc_ast_stmt_case_init(stmt, expr, statement, pos);
    return stmt;
}

static scc_ast_stmt_t *parse_default_statement(scc_parser_t *parser,
                                               scc_pos_t pos) {
    LOG_TRACE("parse_default_statement()");
    if (!scc_parser_consume_if(parser, SCC_TOK_DEFAULT)) {
        return nullptr;
    }

    if (!scc_parser_consume_if(parser, SCC_TOK_COLON)) {
        SCC_ERROR(scc_parser_got_current_pos(parser),
                  "Expected constant expression after case.");
        return nullptr;
    }

    scc_ast_stmt_t *statement = scc_parse_statement(parser);
    if (statement == nullptr) {
        Panic("expect stmt");
    }

    scc_ast_stmt_t *stmt = SCC_AST_ALLOC_STMT(parser->ast_module);
    scc_ast_stmt_default_init(stmt, statement, pos);
    return stmt;
}

static scc_ast_stmt_t *parse_compound_statement(scc_parser_t *parser,
                                                scc_pos_t pos) {
    LOG_DEBUG("parse_compound_statement()");
    if (!scc_parser_consume_if(parser, SCC_TOK_L_BRACE)) {
        return nullptr;
    }
    scc_ast_block_item_vec_t block_items;
    scc_vec_init(block_items);

    scc_sema_stmt(parser, scc_ast_stmt_t_BEGIN, nullptr);
    while (!scc_parser_consume_if(parser, SCC_TOK_R_BRACE)) {
        /// TODO
        // scc_parse_is_decl();
        scc_ast_node_t *ret = nullptr;
        ret = (scc_ast_node_t *)scc_parse_declaration(parser);
        if (ret == nullptr) {
            ret = (scc_ast_node_t *)scc_parse_statement(parser);
        }
        if (ret == nullptr) {
            SCC_ERROR(scc_parser_got_current_pos(parser), "Invalid statement");
            // TODO free
            parser->errcode = 1;
            return nullptr;
        }
        scc_vec_push(block_items, ret);
    }
    scc_sema_stmt(parser, scc_ast_stmt_t_END, nullptr);

    scc_ast_stmt_t *stmt = SCC_AST_ALLOC_STMT(parser->ast_module);
    scc_ast_stmt_compound_init(stmt, &block_items, pos);
    return stmt;
}

static scc_ast_stmt_t *parse_if_statement(scc_parser_t *parser, scc_pos_t pos) {
    LOG_DEBUG("parse_if_statement()");
    if (!scc_parser_consume_if(parser, SCC_TOK_IF)) {
        return nullptr;
    }

    scc_ast_expr_t *expression = ast_parse_paren_expression(parser);
    scc_ast_stmt_t *statement = scc_parse_statement(parser);
    scc_ast_stmt_t *opt_else = nullptr;

    if (scc_parser_consume_if(parser, SCC_TOK_ELSE)) {
        opt_else = scc_parse_statement(parser);
    } else {
        opt_else = nullptr;
    }

    scc_ast_stmt_t *stmt = SCC_AST_ALLOC_STMT(parser->ast_module);
    scc_ast_stmt_if_init(stmt, expression, statement, opt_else, pos);
    return stmt;
}

static scc_ast_stmt_t *parse_switch_statement(scc_parser_t *parser,
                                              scc_pos_t pos) {
    LOG_DEBUG("parse_switch_statement()");
    if (!scc_parser_consume_if(parser, SCC_TOK_SWITCH)) {
        return nullptr;
    }
    scc_ast_stmt_t *stmt = SCC_AST_ALLOC_STMT(parser->ast_module);
    stmt->base.type = SCC_AST_STMT_SWITCH;

    scc_ast_expr_t *expression = ast_parse_paren_expression(parser);

    scc_sema_stmt(parser, scc_ast_stmt_t_BEGIN, stmt);
    scc_ast_stmt_t *statement = scc_parse_statement(parser);
    scc_sema_stmt(parser, scc_ast_stmt_t_END, stmt);

    scc_ast_stmt_switch_init(stmt, expression, statement, pos);
    return stmt;
}

static scc_ast_stmt_t *parse_while_statement(scc_parser_t *parser,
                                             scc_pos_t pos) {
    LOG_DEBUG("parse_while_statement()");
    if (!scc_parser_consume_if(parser, SCC_TOK_WHILE)) {
        return nullptr;
    }
    scc_ast_stmt_t *stmt = SCC_AST_ALLOC_STMT(parser->ast_module);
    stmt->base.type = SCC_AST_STMT_WHILE;

    scc_ast_expr_t *expression = ast_parse_paren_expression(parser);

    scc_sema_stmt(parser, scc_ast_stmt_t_BEGIN, stmt);
    scc_ast_stmt_t *statement = scc_parse_statement(parser);
    scc_sema_stmt(parser, scc_ast_stmt_t_END, stmt);

    scc_ast_stmt_while_init(stmt, expression, statement, pos);
    return stmt;
}

static scc_ast_stmt_t *parse_do_while_statement(scc_parser_t *parser,
                                                scc_pos_t pos) {
    LOG_DEBUG("parse_do_while_statement()");
    if (!scc_parser_consume_if(parser, SCC_TOK_DO)) {
        return nullptr;
    }
    scc_ast_stmt_t *stmt = SCC_AST_ALLOC_STMT(parser->ast_module);
    stmt->base.type = SCC_AST_STMT_DO_WHILE;

    scc_sema_stmt(parser, scc_ast_stmt_t_BEGIN, stmt);
    scc_ast_stmt_t *statement = scc_parse_statement(parser);
    scc_sema_stmt(parser, scc_ast_stmt_t_END, stmt);

    if (!scc_parser_consume_if(parser, SCC_TOK_WHILE)) {
        SCC_ERROR(scc_parser_got_current_pos(parser),
                  "Expected 'while' after do.");
        // TODO 使用更好的错误处理，未来应当采用更好的内存管理器
        return nullptr;
    }
    scc_ast_expr_t *expression = ast_parse_paren_expression(parser);

    if (!scc_parser_consume_if(parser, SCC_TOK_SEMICOLON)) {
        SCC_ERROR(scc_parser_got_current_pos(parser),
                  "Expected semicolon after jump statement.");
    }
    scc_ast_stmt_do_while_init(stmt, expression, statement, pos);
    return stmt;
}

static scc_ast_stmt_t *parse_for_statement(scc_parser_t *parser,
                                           scc_pos_t pos) {
    LOG_DEBUG("parse_for_statement()");
    if (!scc_parser_consume_if(parser, SCC_TOK_FOR)) {
        return nullptr;
    }

    /*
    for ( expression(opt) ; expression(opt) ; expression(opt) ) statement
    for ( declaration expression(opt) ; expression(opt) ) statement
    */

    if (!scc_parser_consume_if(parser, SCC_TOK_L_PAREN)) {
        SCC_ERROR(scc_parser_got_current_pos(parser),
                  "Expected '(' before like `( expression )` .");
    }
    scc_ast_stmt_t *stmt = SCC_AST_ALLOC_STMT(parser->ast_module);
    stmt->base.type = SCC_AST_STMT_FOR;

    scc_ast_node_t *init = nullptr;
    scc_ast_expr_t *cond = nullptr;
    scc_ast_expr_t *incr = nullptr;
    scc_ast_stmt_t *body = nullptr;

    // TODO use decl or expr
    init = (scc_ast_node_t *)scc_parse_declaration(parser);
    if (init == nullptr) {
        init = (scc_ast_node_t *)scc_parse_expression(parser);
        if (!scc_parser_consume_if(parser, SCC_TOK_SEMICOLON)) {
            SCC_ERROR(scc_parser_got_current_pos(parser),
                      "Expected semicolon in for statement.");
        }
    }

    cond = scc_parse_expression(parser);

    if (!scc_parser_consume_if(parser, SCC_TOK_SEMICOLON)) {
        SCC_ERROR(scc_parser_got_current_pos(parser),
                  "Expected semicolon in for statement.");
    }

    incr = scc_parse_expression(parser);

    if (!scc_parser_consume_if(parser, SCC_TOK_R_PAREN)) {
        SCC_ERROR(scc_parser_got_current_pos(parser),
                  "Expected ')' after like `( expression )` .");
    }

    scc_sema_stmt(parser, scc_ast_stmt_t_BEGIN, stmt);
    body = scc_parse_statement(parser);
    scc_sema_stmt(parser, scc_ast_stmt_t_END, stmt);

    scc_ast_stmt_for_init(stmt, init, cond, incr, body, pos);
    return stmt;
}

static scc_ast_stmt_t *parse_jump_statement(scc_parser_t *parser,
                                            scc_pos_t pos) {
    LOG_DEBUG("parse_jump_statement()");
    scc_ast_stmt_t *stmt = SCC_AST_ALLOC_STMT(parser->ast_module);

    if (scc_parser_consume_if(parser, SCC_TOK_GOTO)) {
        scc_lexer_tok_t tok = {0};
        if (scc_parser_next_consume(parser, &tok)) {
            scc_ast_stmt_goto_init(
                stmt,
                scc_ast_module_intern(parser->ast_module,
                                      scc_str_as_cstr(&tok.lexeme)),
                pos);
        } else {
            SCC_ERROR(scc_parser_got_current_pos(parser),
                      "Expected label after goto.");
        }
    } else if (scc_parser_consume_if(parser, SCC_TOK_CONTINUE)) {
        scc_ast_stmt_continue_init(stmt, pos);
    } else if (scc_parser_consume_if(parser, SCC_TOK_BREAK)) {
        scc_ast_stmt_break_init(stmt, pos);
    } else if (scc_parser_consume_if(parser, SCC_TOK_RETURN)) {
        scc_ast_stmt_return_init(stmt, scc_parse_expression(parser), pos);
    } else {
        UNREACHABLE();
    }

    if (!scc_parser_consume_if(parser, SCC_TOK_SEMICOLON)) {
        SCC_ERROR(scc_parser_got_current_pos(parser),
                  "Expected semicolon after jump statement.");
    }
    return stmt;
}

static scc_ast_stmt_t *parse_expression_statement(scc_parser_t *parser,
                                                  scc_pos_t pos) {
    LOG_TRACE("parse_expression_statement()");

    if (scc_parser_consume_if(parser, SCC_TOK_SEMICOLON)) {
        scc_ast_stmt_t *stmt = SCC_AST_ALLOC_STMT(parser->ast_module);
        scc_ast_stmt_expr_init(stmt, nullptr, pos);
        return stmt;
    }

    scc_ast_expr_t *expr = scc_parse_expression(parser);
    if (expr == nullptr) {
        return nullptr;
    }

    scc_ast_stmt_t *stmt = SCC_AST_ALLOC_STMT(parser->ast_module);
    scc_ast_stmt_expr_init(stmt, expr, pos);

    if (!scc_parser_consume_if(parser, SCC_TOK_SEMICOLON)) {
        SCC_ERROR(scc_parser_got_current_pos(parser),
                  "Expected semicolon after expression.");
    }
    return stmt;
}

scc_ast_stmt_t *scc_parse_statement(scc_parser_t *parser) {
    LOG_DEBUG("scc_parse_statement()");
    scc_ast_stmt_t *stmt;
    const scc_lexer_tok_t *tok_ref;
    tok_ref = scc_parser_peek(parser);
    if (!tok_ref) {
        return nullptr;
    }
    scc_pos_t pos = tok_ref->loc;
    switch (tok_ref->type) {
    /*
    (6.8.1)
        labeled-statement:
            identifier : statement
            case constant-expression : statement
            default : statement
    */
    case SCC_TOK_IDENT:
        scc_parser_next(parser);
        tok_ref = scc_parser_next(parser);
        if (tok_ref == nullptr || tok_ref->type != SCC_TOK_COLON) {
            scc_parser_reset(parser);
            break;
        }
        scc_parser_reset(parser);
        stmt = parse_label_statement(parser, pos);
        goto RETURN;
    case SCC_TOK_CASE: {
        stmt = parse_case_statement(parser, pos);
        goto RETURN;
    }
    case SCC_TOK_DEFAULT:
        stmt = parse_default_statement(parser, pos);
        goto RETURN;
    /*
    (6.8.2)
        compound-statement:
            { block-item-list(opt) }
    (6.8.2)
        block-item-list:
            block-item
            block-item-list block-item
    (6.8.2)
        block-item:
            declaration
            statement
    */
    case SCC_TOK_L_BRACE:
        LOG_TRACE("  stmt: compound");
        stmt = parse_compound_statement(parser, pos);
        goto RETURN;
    /*
    (6.8.4)
        selection-statement:
            if ( expression ) statement
            if ( expression ) statement else statement
            switch ( expression ) statement
    */
    case SCC_TOK_IF:
        LOG_TRACE("  stmt: if");
        stmt = parse_if_statement(parser, pos);
        goto RETURN;
    case SCC_TOK_SWITCH:
        LOG_TRACE("  stmt: switch");
        stmt = parse_switch_statement(parser, pos);
        goto RETURN;
    /*
    (6.8.5)
        iteration-statement:
            while ( expression ) statement
            do statement while ( expression );
            for ( expression(opt) ; expression(opt) ; expression(opt) )
                statement
            for ( declaration expression(opt) ; expression(opt) )
                statement
    */
    case SCC_TOK_WHILE:
        LOG_TRACE("  stmt: while");
        stmt = parse_while_statement(parser, pos);
        goto RETURN;
    case SCC_TOK_DO:
        LOG_TRACE("  stmt: do-while");
        stmt = parse_do_while_statement(parser, pos);
        goto RETURN;
    case SCC_TOK_FOR:
        LOG_TRACE("  stmt: for");
        stmt = parse_for_statement(parser, pos);
        goto RETURN;
    /*
    (6.8.6)
        jump-statement:
            goto identifier ;
            continue ;
            break ;
            return expression(opt) ;
    */
    case SCC_TOK_GOTO:
        LOG_TRACE("  stmt: goto");
        stmt = parse_jump_statement(parser, pos);
        goto RETURN;
    case SCC_TOK_CONTINUE:
        LOG_TRACE("  stmt: continue");
        stmt = parse_jump_statement(parser, pos);
        goto RETURN;
    case SCC_TOK_BREAK:
        LOG_TRACE("  stmt: break");
        stmt = parse_jump_statement(parser, pos);
        goto RETURN;
    case SCC_TOK_RETURN:
        LOG_TRACE("  stmt: return");
        stmt = parse_jump_statement(parser, pos);
        goto RETURN;
    default:
        break;
    }
    /*
    (6.8.3)
        expression-statement:
            expression(opt) ;
    */
    stmt = parse_expression_statement(parser, pos);
RETURN:
    scc_parser_reset(parser);
    scc_parse_stmt_sema(parser, stmt);
    return stmt;
}
