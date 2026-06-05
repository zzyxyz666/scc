#include <scc_pproc_log.h>

#include <scc_lexer_utils.h>
#include <scc_pproc.h>

cbool scc_pproc_parse_if_need_skip(scc_pproc_t *pp, scc_tok_type_t type) {
    if (pp->enable == true) {
        return false;
    }

    if (scc_vec_size(pp->if_stack) == 0) {
        return false;
    }

    scc_pproc_if_t *top =
        &scc_vec_at(pp->if_stack, scc_vec_size(pp->if_stack) - 1);
    pp->enable = top->active;

    if ((type == SCC_PP_TOK_IF || type == SCC_PP_TOK_IFDEF ||
         type == SCC_PP_TOK_IFNDEF || type == SCC_PP_TOK_ELIFDEF ||
         type == SCC_PP_TOK_ELIFNDEF || type == SCC_PP_TOK_ELSE ||
         type == SCC_PP_TOK_ELIF || type == SCC_PP_TOK_ENDIF)) {
        return false;
    }
    return true;
}

static void in_if(scc_pproc_t *pp, cbool enable) {
    scc_pproc_if_t new_if;

    if (pp->enable) {
        new_if.active = enable;
        new_if.found_true = enable;
        new_if.seen_else = false;
        pp->enable = enable;
    } else {
        // to disable hole stack if we are in disabled state
        new_if.active = false;
        new_if.found_true = true;
        new_if.seen_else = false;
    }
    scc_vec_push(pp->if_stack, new_if);
}

static void in_elif(scc_pproc_t *pp, scc_pproc_if_t *top, cbool enable) {
    if (top->found_true) {
        top->active = false;
    } else {
        if (enable) {
            top->found_true = true;
        }
        top->active = enable;
    }
    pp->enable = top->active;
}

static void in_else(scc_pproc_t *pp, scc_pproc_if_t *top) {
    if (top->found_true) {
        top->active = false;
    } else {
        top->active = true;
        top->found_true = true;
    }

    top->seen_else = true;
    pp->enable = top->active;
}

static void in_endif(scc_pproc_t *pp) {
    if (scc_vec_size(pp->if_stack) == 0) {
        LOG_ERROR("#endif without #if");
    } else {
        (void)scc_vec_pop(pp->if_stack);
    }
    if (scc_vec_size(pp->if_stack) == 0) {
        pp->enable = true;
    } else {
        pp->enable =
            scc_vec_at(pp->if_stack, scc_vec_size(pp->if_stack) - 1).active;
    }
}

cbool scc_pproc_parse_if_defined(scc_pproc_t *pp, scc_tok_type_t type,
                                 const scc_lexer_tok_t *tok) {
    int defined = 0;
    if (tok) {
        defined = (scc_pproc_macro_table_get(&pp->macro_table,
                                             &(tok->lexeme)) != nullptr);
    }
    switch (type) {
    case SCC_PP_TOK_IFDEF:
    case SCC_PP_TOK_IFNDEF: {
        cbool condition = (type == SCC_PP_TOK_IFDEF) ? defined : !defined;
        in_if(pp, condition);
        break;
    }
    case SCC_PP_TOK_ELIFDEF:
    case SCC_PP_TOK_ELIFNDEF: {
        if (scc_vec_size(pp->if_stack) == 0) {
            LOG_ERROR("#elif without #if");
            return false;
        }
        scc_pproc_if_t *top =
            &scc_vec_at(pp->if_stack, scc_vec_size(pp->if_stack) - 1);
        if (top->seen_else) {
            LOG_ERROR("#elif after #else");
            return false;
        }

        int condition = (type == SCC_PP_TOK_ELIFDEF) ? defined : !defined;
        in_elif(pp, top, condition);
        break;
    }
    case SCC_PP_TOK_ELSE: {
        if (scc_vec_size(pp->if_stack) == 0) {
            LOG_ERROR("#else without #if");
            return false;
        }
        scc_pproc_if_t *top =
            &scc_vec_at(pp->if_stack, scc_vec_size(pp->if_stack) - 1);
        if (top->seen_else) {
            LOG_ERROR("multiple #else");
            return false;
        }
        in_else(pp, top);
        break;
    }
    case SCC_PP_TOK_ENDIF: {
        in_endif(pp);
        break;
    }
    default: {
        LOG_FATAL("unexpected directive");
    }
    }
    return true;
}

static int parse_constant_condition(scc_pproc_t *pp,
                                    scc_lexer_tok_ring_t *tok_ring) {
    (void)pp; // TODO
    int ok;
    scc_lexer_tok_t tok = {0};
    ok = scc_lexer_next_non_blank(tok_ring, &tok);
    if (ok == false) {
        scc_lexer_tok_drop(&tok);
        LOG_FATAL("unexpected EOF");
    }
    int res = false;

    if (tok.type == SCC_TOK_INT_LITERAL) {
        // got int
        const char *intstr = scc_str_as_cstr(&tok.lexeme);
        for (int i = scc_str_len(&tok.lexeme) - 1; i >= 0; i--) {
            res = res * 10 + intstr[i] - '0';
        }
    } else {
        scc_lexer_tok_drop(&tok);
    }

    while (1) {
        scc_ring_next_consume(*tok_ring, tok, ok);
        if (ok == false) {
            break;
        }
        scc_lexer_tok_drop(&tok);
    }
    scc_ring_free(*tok_ring);
    return res;
}

cbool scc_pproc_parse_if_condition(scc_pproc_t *pp, scc_tok_type_t type,
                                   scc_lexer_tok_ring_t *tok_ring) {
    int condition = parse_constant_condition(pp, tok_ring) != 0;

    // 根据指令类型更新条件编译栈
    switch (type) {
    case SCC_PP_TOK_IF: {
        in_if(pp, condition);
        break;
    }
    case SCC_PP_TOK_ELIF: {
        if (scc_vec_size(pp->if_stack) == 0) {
            SCC_ERROR(pp->cur_ring->data[pp->cur_ring->head].loc,
                      "#elif without #if");
            return false;
        }
        scc_pproc_if_t *top =
            &scc_vec_at(pp->if_stack, scc_vec_size(pp->if_stack) - 1);
        if (top->seen_else) {
            LOG_ERROR("#elif after #else");
            return false;
        }
        in_elif(pp, top, condition);
        break;
    }
    default:
        LOG_FATAL("unexpected directive in parse_if_condition");
    }
    return true;
}
