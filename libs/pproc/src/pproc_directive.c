#include <scc_pproc_log.h>

#include <pproc_expand.h>
#include <scc_core_ring.h>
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
    Assert(ring != nullptr && args != nullptr);
    scc_lexer_tok_t tok = {0};
    int depth = 0;
    int ok;
    do {
        scc_ring_next_consume(*ring, tok, ok);
        // ok = scc_lexer_next_non_blank(ring, &tok);
        if (!ok) {
            return;
        }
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
    scc_lexer_tok_t tok = {0};
    ok = scc_lexer_next_non_blank(pp->cur_ring, &tok);
    if (!ok || tok.type == SCC_TOK_EOF || tok.type == SCC_TOK_ENDLINE) {
        scc_lexer_tok_drop(&tok);
        return;
    } else {
        scc_vec_push(macro->replaces, tok);
    }
    while (1) {
        scc_ring_next_consume(*pp->cur_ring, tok, ok);
        if (!ok)
            break;
        if (scc_get_tok_subtype(tok.type) == SCC_TOK_SUBTYPE_COMMENT) {
            scc_lexer_tok_drop(&tok);
            continue;
        }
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
        } else if (scc_get_tok_subtype(arg->type) ==
                   SCC_TOK_SUBTYPE_IDENTIFIER) {
            if (idx++ % 2 != 0) {
                LOG_FATAL("ERROR");
            }
            scc_vec_push(macro->params, *arg);
        } else if (arg->type == SCC_TOK_ELLIPSIS) {
            if (idx++ % 2 != 0) {
                LOG_FATAL("ERROR");
            }
            scc_str_t va_args = scc_str_from_cstr("__VA_ARGS__");
            scc_str_drop(&arg->lexeme);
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
    scc_vec_free(args);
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

static void scc_pproc_parse_line_and_expand(scc_pproc_t *pp,
                                            scc_lexer_tok_ring_t *out_ring,
                                            cbool need_parse_defined) {
    int ok;
    scc_lexer_tok_t tok;
    scc_lexer_tok_ring_t *stream = pp->cur_ring;
    scc_lexer_tok_vec_t org_toks;
    scc_vec_init(org_toks);
    while (1) {
        scc_ring_next_consume(*stream, tok, ok);
        if (ok == false)
            break;
        scc_vec_push(org_toks, tok);
        if (tok.type == SCC_TOK_ENDLINE)
            break;
    }
    scc_lexer_tok_vec_t out_vec;
    scc_pproc_expand_by_vec(&pp->macro_table, &org_toks, &out_vec,
                            need_parse_defined, pp->config.keep_original_pos);
    *out_ring = scc_lexer_array_to_ring(&out_vec);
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
        SCC_ERROR(tok.loc, "invalid preprocessing directive");
        goto ERROR;
    }
    int ret =
        keyword_cmp(scc_str_as_cstr(&tok.lexeme), scc_str_len(&tok.lexeme));
    if (ret == -1) {
        scc_lexer_tok_drop(&tok);
        SCC_ERROR(tok.loc, "expected preprocessor directive name, got '%s'",
                  scc_str_as_cstr(&tok.lexeme));
        goto ERROR;
    }
    scc_tok_type_t type = keywords[ret].tok_type;

    if (scc_pproc_parse_if_need_skip(pp, type)) {
        scc_lexer_tok_drop(&tok);
        scc_lexer_skip_until_newline(pp->cur_ring);
        return;
    }

    switch (type) {
    case SCC_PP_TOK_DEFINE: {
        scc_lexer_tok_drop(&tok);
        scc_lexer_next_non_blank(pp->cur_ring, &tok);
        if (scc_get_tok_subtype(tok.type) != SCC_TOK_SUBTYPE_IDENTIFIER) {
            SCC_ERROR(tok.loc, "expected identifier after '#define'");
            scc_lexer_tok_drop(&tok);
            goto ERROR;
        }
        scc_lexer_tok_t next_tok;
        scc_ring_peek(*pp->cur_ring, next_tok, ok);
        if (!ok) {
            SCC_ERROR(tok.loc, "unexpected end of file in macro definition");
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
            SCC_ERROR(tok.loc, "expected identifier after '#undef'");
            goto ERROR;
        }
        scc_pproc_macro_table_remove(&pp->macro_table, &tok.lexeme);
        scc_lexer_tok_drop(&tok);
        scc_lexer_next_non_blank(pp->cur_ring, &tok);
        if (tok.type != SCC_TOK_ENDLINE) {
            scc_lexer_tok_drop(&tok);
            SCC_ERROR(tok.loc, "expected newline after '#undef'");
            goto ERROR;
        }
        scc_lexer_tok_drop(&tok);
        return;
    }
    case SCC_PP_TOK_INCLUDE: {
        scc_lexer_tok_ring_t out_ring;
        scc_pproc_parse_line_and_expand(pp, &out_ring, false);
        scc_pproc_parse_include(pp, &tok, &out_ring);
        return;
    }
    case SCC_PP_TOK_IFDEF:
    case SCC_PP_TOK_IFNDEF:
    case SCC_PP_TOK_ELIFDEF:
    case SCC_PP_TOK_ELIFNDEF: {
        scc_lexer_tok_drop(&tok);
        if (!scc_lexer_next_non_blank(pp->cur_ring, &tok) ||
            tok.type != SCC_TOK_IDENT) {
            scc_lexer_tok_drop(&tok);
            SCC_ERROR(tok.loc, "expected identifier after "
                               "'#ifdef'/'#ifndef'/'#elifdef'/'#elifndef'");
        } else {
            scc_pproc_parse_if_defined(pp, type, &tok);
            scc_lexer_tok_drop(&tok);
        }
        scc_lexer_skip_until_newline(pp->cur_ring);
        return;
    }
    case SCC_PP_TOK_ELSE:
    case SCC_PP_TOK_ENDIF: {
        scc_lexer_tok_drop(&tok);
        scc_pproc_parse_if_defined(pp, type, nullptr);
        scc_lexer_skip_until_newline(pp->cur_ring);
        return;
    }
    case SCC_PP_TOK_IF:
    case SCC_PP_TOK_ELIF: {
        scc_lexer_tok_drop(&tok);
        scc_lexer_tok_ring_t out_ring;
        scc_pproc_parse_line_and_expand(pp, &out_ring, true);
        scc_pproc_parse_if_condition(pp, type, &out_ring);
        return;
    }
    case SCC_PP_TOK_LINE:
        goto ERROR;
    case SCC_PP_TOK_EMBED:
        goto ERROR;
#define __SCC_PPROC_LOG_ERR()                                                  \
    do {                                                                       \
        scc_lexer_tok_drop(&tok);                                              \
        while (1) {                                                            \
            ok = scc_lexer_next_non_blank(pp->cur_ring, &tok);                 \
            if (tok.type == SCC_TOK_ENDLINE || ok == false) {                  \
                return;                                                        \
            }                                                                  \
            if (scc_get_tok_subtype(tok.type) == SCC_TOK_SUBTYPE_LITERAL) {    \
                SCC_ERROR(tok.loc, "%s", scc_str_as_cstr(&tok.lexeme));        \
            }                                                                  \
            scc_lexer_tok_drop(&tok);                                          \
        }                                                                      \
        return;                                                                \
    } while (0)

#define __SCC_PPROC_LOG_WARN()                                                 \
    do {                                                                       \
        scc_lexer_tok_drop(&tok);                                              \
        while (1) {                                                            \
            ok = scc_lexer_next_non_blank(pp->cur_ring, &tok);                 \
            if (tok.type == SCC_TOK_ENDLINE || ok == false) {                  \
                return;                                                        \
            }                                                                  \
            if (scc_get_tok_subtype(tok.type) == SCC_TOK_SUBTYPE_LITERAL) {    \
                SCC_WARN(tok.loc, "%s", scc_str_as_cstr(&tok.lexeme));         \
            }                                                                  \
            scc_lexer_tok_drop(&tok);                                          \
        }                                                                      \
        return;                                                                \
    } while (0)
    case SCC_PP_TOK_ERROR: {
        __SCC_PPROC_LOG_ERR();
    }
    case SCC_PP_TOK_WARNING: {
        __SCC_PPROC_LOG_WARN();
    }
    case SCC_PP_TOK_PRAGMA:
        SCC_WARN(tok.loc, "pragma ignored");
        scc_lexer_skip_until_newline(pp->cur_ring);
        return;
    default:
        break;
    }
ERROR:
    LOG_WARN("Unhandled directive: %s", scc_str_as_cstr(&tok.lexeme));
    scc_lexer_skip_until_newline(pp->cur_ring);
}
