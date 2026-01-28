/*
415
ISO/IEC 9899:TC3
Committee Draft — Septermber 7, 2007
WG14/N1256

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
#include <parser.h>

static inline scc_ast_stmt_t *ast_stmt_alloc() {
    scc_ast_stmt_t *stmt = (scc_ast_stmt_t *)scc_malloc(sizeof(scc_ast_stmt_t));
    Assert(stmt != null);
    stmt->base.type = SCC_AST_TRANSLATION_UNIT;
    stmt->base.loc = scc_pos_create();
    return stmt;
}

static inline scc_ast_expr_t *ast_parse_paren_expression(scc_parser_t *parser) {
    if (!scc_parse_consume_if(parser->lex_stream, SCC_TOK_L_PAREN)) {
        LOG_ERROR("Expected '(' before like `( expression )` .");
    }

    scc_ast_expr_t *ret = scc_parse_expression(parser);

    if (!scc_parse_consume_if(parser->lex_stream, SCC_TOK_R_PAREN)) {
        LOG_ERROR("Expected ')' after like `( expression )` .");
    }
    return ret;
}

static scc_ast_stmt_t *parse_label_statement(scc_parser_t *parser) {
    const scc_lexer_tok_t *tok = scc_lexer_stream_current(parser->lex_stream);
    if (!scc_parse_consume_if(parser->lex_stream, SCC_TOK_IDENT)) {
        return null;
    }

    if (!scc_parse_consume_if(parser->lex_stream, SCC_TOK_COLON)) {
        LOG_ERROR("Expected constant expression after case.");
        return null;
    }

    scc_ast_stmt_t *statement = scc_parse_statement(parser);
    if (statement == null) {
        Panic("expect stmt");
    }

    scc_ast_stmt_t *stmt = ast_stmt_alloc();
    Assert(stmt != null);

    stmt->base.type = SCC_AST_STMT_LABEL;
    // TODO maybe use cstring
    stmt->label_stmt.label = tok->value.cstr.data;
    stmt->label_stmt.stmt = statement;
    return stmt;
}

static scc_ast_stmt_t *parse_case_statement(scc_parser_t *parser) {
    if (!scc_parse_consume_if(parser->lex_stream, SCC_TOK_CASE)) {
        return null;
    }

    scc_ast_expr_t *expr = null;
    // TODO  = scc_parser_constant_expression();

    if (!scc_parse_consume_if(parser->lex_stream, SCC_TOK_COLON)) {
        LOG_ERROR("Expected constant expression after case.");
        return null;
    }

    scc_ast_stmt_t *statement = scc_parse_statement(parser);
    if (statement == null) {
        Panic("expect stmt");
    }

    scc_ast_stmt_t *stmt = ast_stmt_alloc();
    Assert(stmt != null);
    stmt->case_stmt.expr = expr;
    stmt->base.type = SCC_AST_STMT_CASE;
    stmt->case_stmt.stmt = statement;
    return stmt;
}

static scc_ast_stmt_t *parse_default_statement(scc_parser_t *parser) {
    if (!scc_parse_consume_if(parser->lex_stream, SCC_TOK_DEFAULT)) {
        return null;
    }

    if (!scc_parse_consume_if(parser->lex_stream, SCC_TOK_COLON)) {
        LOG_ERROR("Expected constant expression after case.");
        return null;
    }

    scc_ast_stmt_t *statement = scc_parse_statement(parser);
    if (statement == null) {
        Panic("expect stmt");
    }
    scc_ast_stmt_t *stmt = ast_stmt_alloc();
    Assert(stmt != null);
    stmt->base.type = SCC_AST_STMT_DEFAULT;
    stmt->default_stmt.stmt = statement;

    return stmt;
}

static scc_ast_stmt_t *parse_compound_statement(scc_parser_t *parser) {
    if (!scc_parse_consume_if(parser->lex_stream, SCC_TOK_L_BRACE)) {
        return null;
    }
    scc_ast_stmt_t *stmt = ast_stmt_alloc();
    stmt->base.type = SCC_AST_STMT_COMPOUND;

    scc_vec_init(stmt->compound.block_items);
    while (!scc_parse_consume_if(parser->lex_stream, SCC_TOK_R_BRACE)) {
        /// TODO
        // scc_parse_is_decl();
        scc_ast_node_type_t *ret = null;
        ret = (scc_ast_node_type_t *)scc_parse_declaration(parser);
        if (ret == null) {
            ret = (scc_ast_node_type_t *)scc_parse_statement(parser);
        }
        if (ret == null) {
            LOG_ERROR("Invalid statement");
            // TODO
            scc_free(stmt);
            return null;
        }
        scc_vec_push(stmt->compound.block_items, ret);
    }
    return stmt;
}

static scc_ast_stmt_t *parse_if_statement(scc_parser_t *parser) {
    if (!scc_parse_consume_if(parser->lex_stream, SCC_TOK_IF)) {
        return null;
    }

    scc_ast_expr_t *expression = ast_parse_paren_expression(parser);
    scc_ast_stmt_t *statement = scc_parse_statement(parser);

    scc_ast_stmt_t *stmt = ast_stmt_alloc();
    stmt->base.type = SCC_AST_STMT_IF;
    stmt->if_stmt.cond = expression;
    stmt->if_stmt.then_stmt = statement;
    if (scc_parse_consume_if(parser->lex_stream, SCC_TOK_ELSE)) {
        stmt->if_stmt.opt_else_stmt = scc_parse_statement(parser);
    } else {
        stmt->if_stmt.opt_else_stmt = null;
    }
    return stmt;
}

static scc_ast_stmt_t *parse_switch_statement(scc_parser_t *parser) {
    if (!scc_parse_consume_if(parser->lex_stream, SCC_TOK_SWITCH)) {
        return null;
    }

    scc_ast_expr_t *expression = ast_parse_paren_expression(parser);
    scc_ast_stmt_t *statement = scc_parse_statement(parser);

    scc_ast_stmt_t *stmt = ast_stmt_alloc();
    stmt->base.type = SCC_AST_STMT_SWITCH;
    stmt->switch_stmt.cond = expression;
    stmt->switch_stmt.body = statement;
    return stmt;
}

static scc_ast_stmt_t *parse_while_statement(scc_parser_t *parser) {
    if (!scc_parse_consume_if(parser->lex_stream, SCC_TOK_WHILE)) {
        return null;
    }

    scc_ast_expr_t *expression = ast_parse_paren_expression(parser);
    scc_ast_stmt_t *statement = scc_parse_statement(parser);

    scc_ast_stmt_t *stmt = ast_stmt_alloc();
    stmt->base.type = SCC_AST_STMT_WHILE;
    stmt->while_stmt.cond = expression;
    stmt->while_stmt.body = statement;
    return stmt;
}

static scc_ast_stmt_t *parse_do_while_statement(scc_parser_t *parser) {
    if (!scc_parse_consume_if(parser->lex_stream, SCC_TOK_DO)) {
        return null;
    }

    scc_ast_stmt_t *statement = scc_parse_statement(parser);

    if (!scc_parse_consume_if(parser->lex_stream, SCC_TOK_WHILE)) {
        LOG_ERROR("Expected 'while' after do.");
        // TODO 使用更好的错误处理，未来应当采用更好的内存管理器
        scc_free(statement);
        return null;
    }
    scc_ast_expr_t *expression = ast_parse_paren_expression(parser);

    scc_ast_stmt_t *stmt = ast_stmt_alloc();
    stmt->base.type = SCC_AST_STMT_DO_WHILE;
    stmt->do_while_stmt.cond = expression;
    stmt->do_while_stmt.body = statement;
    return stmt;
}

static scc_ast_stmt_t *parse_for_statement(scc_parser_t *parser) {
    if (!scc_parse_consume_if(parser->lex_stream, SCC_TOK_FOR)) {
        return null;
    }

    /*
    for ( expression(opt) ; expression(opt) ; expression(opt) ) statement
    for ( declaration expression(opt) ; expression(opt) ) statement
    */

    if (!scc_parse_consume_if(parser->lex_stream, SCC_TOK_L_PAREN)) {
        LOG_ERROR("Expected '(' before like `( expression )` .");
    }

    scc_ast_stmt_t *stmt = ast_stmt_alloc();
    stmt->base.type = SCC_AST_STMT_FOR;

    // TODO use decl or expr
    stmt->for_stmt.init = (scc_ast_type_t *)scc_parse_expression(parser);

    if (!scc_parse_consume_if(parser->lex_stream, SCC_TOK_SEMICOLON)) {
        LOG_ERROR("Expected semicolon in for statement.");
    }

    stmt->for_stmt.cond = scc_parse_expression(parser);

    if (!scc_parse_consume_if(parser->lex_stream, SCC_TOK_SEMICOLON)) {
        LOG_ERROR("Expected semicolon in for statement.");
    }

    stmt->for_stmt.iter = scc_parse_expression(parser);

    if (!scc_parse_consume_if(parser->lex_stream, SCC_TOK_R_PAREN)) {
        LOG_ERROR("Expected ')' after like `( expression )` .");
    }

    stmt->for_stmt.body = scc_parse_statement(parser);

    return stmt;
}

static scc_ast_stmt_t *parse_jump_statement(scc_parser_t *parser) {
    scc_ast_stmt_t *stmt = ast_stmt_alloc();

    if (scc_parse_consume_if(parser->lex_stream, SCC_TOK_GOTO)) {
        stmt->base.type = SCC_AST_STMT_GOTO;
        if (scc_parse_is(parser->lex_stream, SCC_TOK_IDENT)) {
            const scc_lexer_tok_t *tok =
                scc_lexer_stream_current(parser->lex_stream);
            stmt->goto_stmt.label = tok->value.cstr.data;
            scc_lexer_stream_consume(parser->lex_stream);
        } else {
            LOG_ERROR("Expected label after goto.");
        }
    } else if (scc_parse_consume_if(parser->lex_stream, SCC_TOK_CONTINUE)) {
        stmt->base.type = SCC_AST_STMT_CONTINUE;
    } else if (scc_parse_consume_if(parser->lex_stream, SCC_TOK_BREAK)) {
        stmt->base.type = SCC_AST_STMT_BREAK;
    } else if (scc_parse_consume_if(parser->lex_stream, SCC_TOK_RETURN)) {
        stmt->base.type = SCC_AST_STMT_RETURN;
        stmt->return_stmt.expr = scc_parse_expression(parser);
    } else {
        UNREACHABLE();
    }

    if (!scc_parse_consume_if(parser->lex_stream, SCC_TOK_SEMICOLON)) {
        LOG_ERROR("Expected semicolon after jump statement.");
    }
    return stmt;
}

static scc_ast_stmt_t *parse_expression_statement(scc_parser_t *parser) {
    scc_ast_stmt_t *stmt = ast_stmt_alloc();
    stmt->base.type = SCC_AST_STMT_EXPR;

    if (scc_parse_consume_if(parser->lex_stream, SCC_TOK_SEMICOLON)) {
        stmt->expr.expr = null;
        return stmt;
    }

    stmt->expr.expr = scc_parse_expression(parser);
    if (stmt->expr.expr == null) {
        // TODO
        scc_free(stmt);
        return null;
    }

    if (!scc_parse_consume_if(parser->lex_stream, SCC_TOK_SEMICOLON)) {
        LOG_ERROR("Expected semicolon after expression.");
    }
    return stmt;
}

scc_ast_stmt_t *scc_parse_statement(scc_parser_t *parser) {
    const scc_lexer_tok_t *tok = scc_lexer_stream_current(parser->lex_stream);
    switch (tok->type) {
    /*
    (6.8.1)
        labeled-statement:
            identifier : statement
            case constant-expression : statement
            default : statement
    */
    case SCC_TOK_IDENT:
        // 注意需要检测下一个 token 是否为冒号，否则将需要判定成表达式语句
        if (!scc_parse_peek_is(parser->lex_stream, 1, SCC_TOK_COLON)) {
            break;
        }
        return parse_label_statement(parser);
    case SCC_TOK_CASE:
        return parse_case_statement(parser);
    case SCC_TOK_DEFAULT:
        return parse_default_statement(parser);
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
        return parse_compound_statement(parser);
    /*
    (6.8.4)
        selection-statement:
            if ( expression ) statement
            if ( expression ) statement else statement
            switch ( expression ) statement
    */
    case SCC_TOK_IF:
        return parse_if_statement(parser);
    case SCC_TOK_SWITCH:
        return parse_switch_statement(parser);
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
        return parse_while_statement(parser);
    case SCC_TOK_DO:
        return parse_do_while_statement(parser);
    case SCC_TOK_FOR:
        return parse_for_statement(parser);
    /*
    (6.8.6)
        jump-statement:
            goto identifier ;
            continue ;
            break ;
            return expression(opt) ;
    */
    case SCC_TOK_GOTO:
    case SCC_TOK_CONTINUE:
    case SCC_TOK_BREAK:
    case SCC_TOK_RETURN:
        return parse_jump_statement(parser);
    default:
        break;
    }
    /*
    (6.8.3)
        expression-statement:
            expression(opt) ;
    */
    return parse_expression_statement(parser);
}
