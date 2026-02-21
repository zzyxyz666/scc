#include <scc_lexer_utils.h>
#include <scc_pproc.h>
static const struct {
    const char *name;
    scc_tok_type_t tok_type;
} keywords[] = {
#define X(name, type, tok) {#name, tok},
    SCC_PPKEYWORD_TABLE
#undef X
};

// 使用二分查找查找关键字
static inline int keyword_cmp(const char *name, int len) {
    int low = 0;
    int high = sizeof(keywords) / sizeof(keywords[0]) - 1;
    while (low <= high) {
        int mid = (low + high) / 2;
        const char *key = keywords[mid].name;
        int cmp = 0;

        // 自定义字符串比较逻辑
        for (int i = 0; i < len; i++) {
            if (name[i] != key[i]) {
                cmp = (unsigned char)name[i] - (unsigned char)key[i];
                break;
            }
            if (name[i] == '\0')
                break; // 遇到终止符提前结束
        }

        if (cmp == 0) {
            // 完全匹配检查（长度相同）
            if (key[len] == '\0')
                return mid;
            cmp = -1; // 当前关键词比输入长
        }

        if (cmp < 0) {
            high = mid - 1;
        } else {
            low = mid + 1;
        }
    }
    return -1; // Not a keyword.
}

void scc_pproc_parse_macro_arguments(scc_lexer_tok_ring_t *ring,
                                     scc_lexer_tok_vec_t *args, int need_full) {
    Assert(ring != null && args != null);
    scc_lexer_tok_t tok = {0};
    int depth = 0;
    int ok;
    do {
        scc_ring_next_consume(*ring, tok, ok);
        if (!ok) {
            return;
        }
        // scc_lexer_next_non_blank(ring, &tok);
        if (tok.type == SCC_TOK_R_PAREN) {
            depth--;
        }
        ok = depth > 0 || need_full;
        if (ok) {
            scc_vec_push(*args, tok);
        }
        if (tok.type == SCC_TOK_L_PAREN) {
            depth++;
        }
        if (!ok) {
            scc_lexer_tok_drop(&tok);
        }
    } while (depth);
}

static inline void fill_replacements(scc_pproc_t *pp,
                                     scc_pproc_macro_t *macro) {
    int ok;
    scc_lexer_tok_t tok;
    ok = scc_lexer_next_non_blank(pp->cur_ring, &tok);
    if (!ok || tok.type == SCC_TOK_EOF || tok.type == SCC_TOK_ENDLINE) {
        return;
    } else {
        scc_vec_push(macro->replaces, tok);
    }
    while (1) {
        scc_ring_next_consume(*pp->cur_ring, tok, ok);
        if (!ok)
            break;
        if (tok.type == SCC_TOK_EOF || tok.type == SCC_TOK_ENDLINE) {
            scc_lexer_tok_drop(&tok);
            break;
        }
        scc_vec_push(macro->replaces, tok);
    }
}

void scc_pproc_parse_function_macro(scc_pproc_t *pp,
                                    const scc_lexer_tok_t *ident) {
    scc_lexer_tok_vec_t args;
    scc_vec_init(args);
    scc_pproc_parse_macro_arguments(pp->cur_ring, &args, false);
    scc_pproc_macro_t *macro =
        scc_pproc_macro_new(&ident->lexeme, SCC_PP_MACRO_FUNCTION);
    /*
        check and set params
        1. identifier-list(opt)
        2. ...
        3. identifier-list , ...
    */
    int idx = 0;
    scc_vec_foreach(args, i) {
        scc_lexer_tok_t *arg = &scc_vec_at(args, i);
        if (arg->type == SCC_TOK_COMMA) {
            scc_lexer_tok_drop(arg);
            if (idx++ % 2 != 1) {
                LOG_FATAL("ERROR");
            }
        } else if (arg->type == SCC_TOK_IDENT) {
            if (idx++ % 2 != 0) {
                LOG_FATAL("ERROR");
            }
            scc_vec_push(macro->params, *arg);
        } else if (arg->type == SCC_TOK_ELLIPSIS) {
            if (idx++ % 2 != 0) {
                LOG_FATAL("ERROR");
            }
            scc_cstring_t va_args = scc_cstring_from_cstr("__VA_ARGS__");
            scc_cstring_free(&arg->lexeme);
            arg->lexeme = va_args;
            scc_vec_push(macro->params, *arg);
        } else if (scc_get_tok_subtype(arg->type) ==
                       SCC_TOK_SUBTYPE_EMPTYSPACE ||
                   scc_get_tok_subtype(arg->type) == SCC_TOK_SUBTYPE_COMMENT) {
            scc_lexer_tok_drop(arg);
        } else {
            LOG_FATAL("ERROR");
        }
    }
    fill_replacements(pp, macro);
    scc_pproc_macro_table_set(&pp->macro_table, macro);
}

void scc_pproc_parse_object_macro(scc_pproc_t *pp,
                                  const scc_lexer_tok_t *ident) {
    scc_pproc_macro_t *macro =
        scc_pproc_macro_new(&ident->lexeme, SCC_PP_MACRO_OBJECT);
    fill_replacements(pp, macro);
    scc_pproc_macro_table_set(&pp->macro_table, macro);
}

/*
```txt
6.10 Preprocessing directives
    preprocessing-file:
        group(opt)
    group:
        group-part
        group group-part
    group-part:
        if-section
        control-line
        text-line
        # non-directive
    if-section:
        if-group elif-groups(opt) else-group(opt) endif-line
    if-group:
        # if constant-expression new-line group(opt)
        # ifdef identifier new-line group(opt)
        # ifndef identifier new-line group(opt)
    elif-groups:
        elif-group
        elif-groups elif-group
    elif-group:
        #elif constant-expression new-line group(opt)
    else-group:
        # else new-line group(opt)
    endif-line:
        # endif new-line
    control-line:
        # include pp-tokens new-line
        # define identifier replacement-list new-line
        # define identifier lparen identifier-list(opt) )
            replacement-list new-line
        # define identifier lparen ... ) replacement-list new-line
        # define identifier lparen identifier-list ,... )
            replacement-list new-line
        # undef identifier new-line
        # line pp-tokens new-line
        # error pp-tokens(opt) new-line
        # pragma pp-tokens(opt) new-line
        # new-line
    text-line:
        pp-tokens(opt) new-line
    non-directive:
        pp-tokens new-line
    lparen:
        `a ( character not immediately preceded by white-space`
    replacement-list:
        pp-tokens(opt)
    pp-tokens:
        preprocessing-token
        pp-tokens preprocessing-token
    new-line:
        the new-line character
```
 */
void scc_pproc_handle_directive(scc_pproc_t *pp) {
    scc_lexer_tok_t tok = {0};
    int ok = 0;
    scc_ring_next(*pp->cur_ring, tok, ok);
    Assert(ok == true && tok.type == SCC_TOK_SHARP);
    scc_lexer_tok_drop(&tok);

    if (!scc_lexer_next_non_blank(pp->cur_ring, &tok) ||
        scc_get_tok_subtype(tok.type) != SCC_TOK_SUBTYPE_IDENTIFIER) {
        scc_lexer_tok_drop(&tok);
        LOG_ERROR("Invalid preprocessor directive");
        goto ERROR;
    }
    int ret = keyword_cmp(scc_cstring_as_cstr(&tok.lexeme),
                          scc_cstring_len(&tok.lexeme));
    if (ret == -1) {
        scc_lexer_tok_drop(&tok);
        LOG_ERROR("Expected preprocessor keyword, got %s", tok.lexeme);
        goto ERROR;
    }
    scc_tok_type_t type = keywords[ret].tok_type;

    if (scc_vec_size(pp->if_stack) != 0) {
        scc_pproc_if_t *top =
            &scc_vec_at(pp->if_stack, scc_vec_size(pp->if_stack) - 1);
        pp->enable = top->active;
    }
    // 非条件指令，且当前不活动时直接跳过整行
    int is_conditional = 0;
    switch (type) {
    case SCC_PP_TOK_IFDEF:
    case SCC_PP_TOK_IFNDEF:
    case SCC_PP_TOK_ELIFDEF:
    case SCC_PP_TOK_ELIFNDEF:
    case SCC_PP_TOK_ELSE:
    case SCC_PP_TOK_ENDIF:
    case SCC_PP_TOK_IF:
    case SCC_PP_TOK_ELIF:
        is_conditional = 1;
        break;
    default:
        break;
    }
    if (!is_conditional && !pp->enable) {
        scc_lexer_skip_until_newline(pp->cur_ring);
        return;
    }

    switch (type) {
    case SCC_PP_TOK_DEFINE: {
        scc_lexer_tok_drop(&tok);
        scc_lexer_next_non_blank(pp->cur_ring, &tok);
        if (tok.type != SCC_TOK_IDENT) {
            scc_lexer_tok_drop(&tok);
            LOG_ERROR("expected identifier");
            goto ERROR;
        }
        scc_lexer_tok_t next_tok;
        scc_ring_peek(*pp->cur_ring, next_tok, ok);
        if (!ok) {
            LOG_ERROR("unexpected EOF");
            goto ERROR;
        }
        if (next_tok.type == SCC_TOK_L_PAREN) {
            // function macro
            scc_pproc_parse_function_macro(pp, &tok);
        } else {
            // object macro
            scc_pproc_parse_object_macro(pp, &tok);
        }
        scc_lexer_tok_drop(&tok);
        // FIXME
        return;
    }
    case SCC_PP_TOK_UNDEF: {
        scc_lexer_tok_drop(&tok);
        scc_lexer_next_non_blank(pp->cur_ring, &tok);
        if (tok.type != SCC_TOK_IDENT) {
            scc_lexer_tok_drop(&tok);
            LOG_ERROR("expected identifier");
            goto ERROR;
        }
        scc_pproc_macro_table_remove(&pp->macro_table, &tok.lexeme);
        scc_lexer_tok_drop(&tok);
        scc_lexer_next_non_blank(pp->cur_ring, &tok);
        if (tok.type != SCC_TOK_ENDLINE) {
            scc_lexer_tok_drop(&tok);
            LOG_ERROR("expected newline");
            goto ERROR;
        }
        scc_lexer_tok_drop(&tok);
        return;
    }
    case SCC_PP_TOK_INCLUDE:
        scc_pproc_parse_include(pp, &tok);
        return;
    case SCC_PP_TOK_IFDEF:
    case SCC_PP_TOK_IFNDEF: {
        // 解析标识符
        if (!scc_lexer_next_non_blank(pp->cur_ring, &tok) ||
            tok.type != SCC_TOK_IDENT) {
            scc_lexer_tok_drop(&tok);
            LOG_ERROR("expected identifier");
            goto ERROR;
        }
        cbool defined =
            (scc_pproc_macro_table_get(&pp->macro_table, &tok.lexeme) != null);
        cbool condition = (type == SCC_PP_TOK_IFDEF) ? defined : !defined;
        scc_lexer_tok_drop(&tok);

        scc_pproc_if_t new_if;
        new_if.found_true = condition;
        new_if.seen_else = 0;
        new_if.active = pp->enable ? condition : 0;
        scc_vec_push(pp->if_stack, new_if);

        pp->enable = new_if.active;
        scc_lexer_skip_until_newline(pp->cur_ring);
        return;
    }
    case SCC_PP_TOK_ELIFDEF:
    case SCC_PP_TOK_ELIFNDEF: {
        if (scc_vec_size(pp->if_stack) == 0) {
            LOG_ERROR("#elif without #if");
            goto ERROR;
        }
        scc_pproc_if_t *top =
            &scc_vec_at(pp->if_stack, scc_vec_size(pp->if_stack) - 1);
        if (top->seen_else) {
            LOG_ERROR("#elif after #else");
            goto ERROR;
        }
        // 解析标识符
        if (!scc_lexer_next_non_blank(pp->cur_ring, &tok) ||
            tok.type != SCC_TOK_IDENT) {
            scc_lexer_tok_drop(&tok);
            LOG_ERROR("expected identifier");
            goto ERROR;
        }
        int defined =
            (scc_pproc_macro_table_get(&pp->macro_table, &tok.lexeme) != NULL);
        int condition = (type == SCC_PP_TOK_ELIFDEF) ? defined : !defined;
        scc_lexer_tok_drop(&tok);

        if (top->found_true) {
            // 前面已有真分支，本 elif 不激活
            top->active = 0;
        } else {
            if (condition) {
                top->active = 1;
                top->found_true = 1;
            } else {
                top->active = 0;
            }
        }

        // seen_else 仍为 0
        pp->enable = top->active;
        scc_lexer_skip_until_newline(pp->cur_ring);
        return;
    }
    case SCC_PP_TOK_ELSE: {
        if (scc_vec_size(pp->if_stack) == 0) {
            LOG_ERROR("#else without #if");
            goto ERROR;
        }
        scc_pproc_if_t *top =
            &scc_vec_at(pp->if_stack, scc_vec_size(pp->if_stack) - 1);
        if (top->seen_else) {
            LOG_ERROR("multiple #else");
            goto ERROR;
        }

        if (top->found_true) {
            top->active = 0;
        } else {
            top->active = 1;
            top->found_true = 1;
        }

        top->seen_else = 1;

        pp->enable = top->active;
        scc_lexer_skip_until_newline(pp->cur_ring);
        return;
    }
    case SCC_PP_TOK_ENDIF: {
        if (scc_vec_size(pp->if_stack) == 0) {
            LOG_ERROR("#endif without #if");
        } else {
            scc_vec_pop(pp->if_stack);
        }
        if (scc_vec_size(pp->if_stack) == 0) {
            pp->enable = 1;
        } else {
            pp->enable =
                scc_vec_at(pp->if_stack, scc_vec_size(pp->if_stack) - 1).active;
        }
        scc_lexer_skip_until_newline(pp->cur_ring);
        return;
    }
    case SCC_PP_TOK_IF:
    case SCC_PP_TOK_ELIF:
        // parse constant expression
        // 暂不实现表达式求值
        LOG_ERROR("Expression in #if/#elif not implemented");
        scc_lexer_skip_until_newline(pp->cur_ring);
        return;
    case SCC_PP_TOK_LINE:
    case SCC_PP_TOK_EMBED:
        goto ERROR;
    case SCC_PP_TOK_ERROR:
        scc_lexer_tok_drop(&tok);
        while (1) {
            ok = scc_lexer_next_non_blank(pp->cur_ring, &tok);
            if (tok.type == SCC_TOK_ENDLINE || ok == false) {
                return;
            }
            if (scc_get_tok_subtype(tok.type) == SCC_TOK_SUBTYPE_LITERAL) {
                LOG_ERROR(scc_cstring_as_cstr(&tok.lexeme));
            }
            scc_lexer_tok_drop(&tok);
        }
        return;
    case SCC_PP_TOK_WARNING:
        scc_lexer_tok_drop(&tok);
        while (1) {
            ok = scc_lexer_next_non_blank(pp->cur_ring, &tok);
            if (tok.type == SCC_TOK_ENDLINE || ok == false) {
                return;
            }
            if (scc_get_tok_subtype(tok.type) == SCC_TOK_SUBTYPE_LITERAL) {
                LOG_WARN(scc_cstring_as_cstr(&tok.lexeme));
            }
            scc_lexer_tok_drop(&tok);
        }
        return;
    case SCC_PP_TOK_PRAGMA:
        LOG_WARN("Pragma ignored");
        break;
    default:
        break;
    }
ERROR:
    LOG_WARN("Unhandled directive: %s", scc_cstring_as_cstr(&tok.lexeme));
    scc_lexer_skip_until_newline(pp->cur_ring);
}