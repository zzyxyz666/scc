#include <pproc_expand.h>
#include <scc_lexer_utils.h>
#include <scc_pproc.h>

static scc_lexer_tok_t stringify_argument(scc_lexer_tok_vec_t *arg_tokens) {
    // WRITE BY AI
    scc_cstring_t str = scc_cstring_create();
    scc_cstring_append_ch(&str, '\"'); // 左引号

    int need_space = 0; // 是否需要插入空格
    scc_vec_foreach(*arg_tokens, i) {
        scc_lexer_tok_t *tok = &scc_vec_at(*arg_tokens, i);
        if (tok->type == SCC_TOK_BLANK) {
            need_space = 1; // 标记遇到空白
            continue;
        }

        // 需要空格且当前不是第一个有效token，插入一个空格
        if (need_space && i > 0) {
            scc_cstring_append_ch(&str, ' ');
        }

        // 对字符串/字符常量内的 " 和 \ 进行转义
        if (tok->type == SCC_TOK_STRING_LITERAL ||
            tok->type == SCC_TOK_CHAR_LITERAL) {
            // 注意：lex包含两端的引号，需要跳过首尾，转义内部字符
            // 简化：暂不处理内部转义，直接追加
        }
        scc_cstring_append(&str, &tok->lexeme);
        need_space = 0;
    }
    scc_cstring_append_ch(&str, '\"'); // 右引号

    scc_lexer_tok_t result;
    result.type = SCC_TOK_STRING_LITERAL;
    result.lexeme = str;
    return result;
}

static scc_lexer_tok_t concatenate_tokens(const scc_lexer_tok_t *left,
                                          const scc_lexer_tok_t *right) {
    Assert(left != null && right != null);
    scc_cstring_t new_lex = scc_cstring_create();
    scc_cstring_append(&new_lex, &left->lexeme);
    scc_cstring_append(&new_lex, &right->lexeme);

    scc_lexer_t lexer;
    scc_sstream_t sstream;
    // new_lex 所有权转移
    scc_sstream_init_by_buffer(&sstream, scc_cstring_as_cstr(&new_lex),
                               scc_cstring_len(&new_lex), true, 8);
    scc_lexer_init(&lexer, scc_sstream_to_ring(&sstream));
    scc_lexer_tok_ring_t *ring = scc_lexer_to_ring(&lexer, 8, true);

    scc_lexer_tok_t result;
    int ok;
    scc_ring_next_consume(*ring, result, ok);
    if (!ok) {
        scc_lexer_tok_drop(&result);
        return result;
    }
    scc_ring_next_consume(*ring, result, ok);
    if (ok) {
        scc_lexer_tok_drop(&result);
        return result;
    }

    scc_lexer_drop_ring(ring);
    scc_lexer_drop(&lexer);
    scc_sstream_drop(&sstream);
    return result;
}

static inline void scc_copy_expand(scc_pproc_expand_t *expand_ctx,
                                   scc_pproc_expand_t *copyed_ctx,
                                   scc_lexer_tok_ring_t *ring) {

    copyed_ctx->input = ring;
    copyed_ctx->expanded_set = expand_ctx->expanded_set;
    copyed_ctx->macro_table = expand_ctx->macro_table;
    copyed_ctx->need_rescan = false;
    copyed_ctx->need_parse_defined = expand_ctx->need_parse_defined;
    scc_vec_init(copyed_ctx->output);
}

void scc_pproc_expand_by_src(scc_pproc_macro_table_t *macro_table,
                             scc_lexer_tok_ring_t *input,
                             scc_lexer_tok_ring_t *output,
                             const scc_pproc_macro_t *macro) {
    scc_lexer_tok_vec_t expaned_buffer;
    scc_vec_init(expaned_buffer);

    int ok;
    scc_lexer_tok_t tok;
    scc_ring_next_consume(*input, tok, ok);
    if (macro->type == SCC_PP_MACRO_NONE || ok == false) {
        UNREACHABLE();
    } else if (macro->type == SCC_PP_MACRO_OBJECT) {
        scc_vec_push(expaned_buffer, tok);
    } else if (macro->type == SCC_PP_MACRO_FUNCTION) {
        scc_vec_push(expaned_buffer, tok);
        scc_pproc_parse_macro_arguments(input, &expaned_buffer, true);
    }

    scc_pproc_expand_by_vec(macro_table, &expaned_buffer, output, false);
}

void scc_pproc_expand_by_vec(scc_pproc_macro_table_t *macro_table,
                             scc_lexer_tok_vec_t *input,
                             scc_lexer_tok_ring_t *output,
                             cbool need_parse_defined) {
    scc_pproc_expand_t ctx;
    scc_lexer_tok_ring_t ring = scc_lexer_array_to_ring(input);
    ctx.input = &ring;
    ctx.macro_table = macro_table;
    ctx.need_rescan = false;
    ctx.need_parse_defined = need_parse_defined;
    scc_vec_init(ctx.output);
    scc_pproc_macro_table_t expanded_set;
    ctx.expanded_set = &expanded_set;

    scc_pproc_marco_table_init(ctx.expanded_set);
    scc_pproc_expand_macro(&ctx);
    *output = scc_lexer_array_to_ring(&ctx.output);
    scc_pproc_macro_table_drop(ctx.expanded_set);
}

static inline void
split_arguments(scc_pproc_macro_extened_params_t *splited_params,
                scc_lexer_tok_vec_t *raw_args, const scc_pproc_macro_t *macro) {
    scc_lexer_tok_vec_t arg;
    scc_vec_init(arg);

    int named_count = (int)scc_vec_size(macro->params);
    cbool is_variadic =
        (named_count > 0 &&
         scc_vec_at(macro->params, named_count - 1).type == SCC_TOK_ELLIPSIS);

    int depth = 0;

    scc_vec_foreach(*raw_args, i) {
        scc_lexer_tok_t *raw_arg = &scc_vec_at(*raw_args, i);
        if (raw_arg->type == SCC_TOK_L_PAREN) {
            depth++;
        } else if (raw_arg->type == SCC_TOK_R_PAREN) {
            depth--;
        }
        if (depth != 0 || raw_arg->type != SCC_TOK_COMMA ||
            (is_variadic &&
             (int)scc_vec_size(*splited_params) == named_count - 1)) {
            if (scc_vec_size(arg) == 0 && raw_arg->type == SCC_TOK_BLANK) {
                scc_lexer_tok_drop(raw_arg);
            } else {
                scc_vec_push(arg, *raw_arg);
            }
            continue;
        } else {
            scc_lexer_tok_drop(raw_arg);
            if (scc_vec_size(arg) &&
                scc_vec_at(arg, scc_vec_size(arg) - 1).type == SCC_TOK_BLANK) {
                scc_lexer_tok_drop(&scc_vec_pop(arg));
            }
            scc_vec_push(*splited_params, arg);
            scc_vec_init(arg);
        }
    }
    if (scc_vec_size(arg) &&
        scc_vec_at(arg, scc_vec_size(arg) - 1).type == SCC_TOK_BLANK) {
        scc_lexer_tok_drop(&scc_vec_pop(arg));
    }

    scc_vec_push(*splited_params, arg);
    if (is_variadic && (int)scc_vec_size(*splited_params) == named_count - 1) {
        scc_vec_init(arg);
        scc_vec_push(*splited_params, arg);
    }
}

static inline void
expand_arguments(scc_pproc_macro_extened_params_t *expanded_params,
                 scc_pproc_macro_extened_params_t *splited_params,
                 scc_pproc_expand_t *expand_ctx) {
    scc_vec_foreach(*splited_params, i) {
        scc_pproc_expand_t ctx;
        scc_lexer_tok_vec_t splite_param = scc_vec_at(*splited_params, i);
        scc_lexer_tok_vec_t expanded_param;
        scc_vec_init(expanded_param);
        scc_vec_foreach(splite_param, j) {
            scc_lexer_tok_t tok = scc_vec_at(splite_param, j);
            tok.lexeme = scc_cstring_copy(&tok.lexeme);
            scc_vec_push(expanded_param, tok);
        }
        scc_lexer_tok_ring_t ring = scc_lexer_array_to_ring(&expanded_param);
        scc_copy_expand(expand_ctx, &ctx, &ring);
        scc_pproc_expand_macro(&ctx);
        scc_ring_free(ring);
        scc_vec_push(*expanded_params, ctx.output);
    }
}

static inline void
expanded_params_free(scc_pproc_macro_extened_params_t *expanded_params) {
    scc_vec_foreach(*expanded_params, i) {
        scc_lexer_tok_vec_t expanded_param = scc_vec_at(*expanded_params, i);
        scc_vec_foreach(expanded_param, j) {
            scc_lexer_tok_t tok = scc_vec_at(expanded_param, j);
            scc_lexer_tok_drop(&tok);
        }
        scc_vec_free(expanded_param);
    }
    scc_vec_free(*expanded_params);
}

static void rescan(scc_pproc_expand_t *expand_ctx,
                   const scc_pproc_macro_t *macro,
                   scc_lexer_tok_vec_t *tok_buffer) {
    scc_pproc_macro_t *expanded_macro =
        scc_pproc_macro_new(&macro->name, macro->type);
    if (expanded_macro == null) {
        LOG_FATAL("Out of memory");
    }
    scc_pproc_macro_table_set(expand_ctx->expanded_set, expanded_macro);

    scc_pproc_expand_t rescan_ctx;
    scc_lexer_tok_ring_t ring = scc_lexer_array_to_ring(tok_buffer);
    scc_copy_expand(expand_ctx, &rescan_ctx, &ring);
    scc_pproc_expand_macro(&rescan_ctx);
    scc_ring_free(ring);
    scc_vec_foreach(rescan_ctx.output, i) {
        scc_vec_push(expand_ctx->output, scc_vec_at(rescan_ctx.output, i));
    }

    scc_pproc_macro_table_remove(expand_ctx->expanded_set, &macro->name);
}

static int find_params(const scc_lexer_tok_t *tok,
                       const scc_pproc_macro_t *macro) {
    scc_vec_foreach(macro->params, j) {
        if (scc_cstring_cmp(&(tok->lexeme),
                            &(scc_vec_at(macro->params, j).lexeme)) == 0) {
            return j;
        }
    }
    return -1;
}

static inline int got_left_non_blank(int i,
                                     const scc_lexer_tok_vec_t *replaces) {
    int left_idx = i - 1;
    while (left_idx >= 0 &&
           scc_vec_at(*replaces, left_idx).type == SCC_TOK_BLANK) {
        left_idx--;
    }
    return left_idx;
}
static inline int got_right_non_blank(int i,
                                      const scc_lexer_tok_vec_t *replaces) {
    int right_idx = i + 1;
    while (right_idx < (int)scc_vec_size(*replaces) &&
           scc_vec_at(*replaces, right_idx).type == SCC_TOK_BLANK) {
        right_idx++;
    }
    return right_idx;
}

static inline void expand_function_macro(scc_pproc_expand_t *expand_ctx,
                                         const scc_pproc_macro_t *macro) {
    scc_lexer_tok_vec_t tok_buffer;
    scc_vec_init(tok_buffer);

    Assert(macro->type == SCC_PP_MACRO_FUNCTION);
    scc_lexer_tok_vec_t raw_args;
    scc_vec_init(raw_args);
    scc_pproc_parse_macro_arguments(expand_ctx->input, &raw_args, false);

    // collect, fill and expand arg
    scc_pproc_macro_extened_params_t splited_params;
    scc_vec_init(splited_params);
    split_arguments(&splited_params, &raw_args, macro);
    Assert(scc_vec_size(splited_params) >= scc_vec_size(macro->params));

    scc_pproc_macro_extened_params_t expanded_params;
    scc_vec_init(expanded_params);
    expand_arguments(&expanded_params, &splited_params, expand_ctx);
    Assert(scc_vec_size(expanded_params) >= scc_vec_size(macro->params));

    // replace
    scc_vec_foreach(macro->replaces, i) {
        scc_lexer_tok_t tok =
            scc_lexer_tok_copy(&scc_vec_at(macro->replaces, i));
        if (tok.type == SCC_TOK_BLANK) {
            scc_cstring_free(&tok.lexeme);
            tok.lexeme = scc_cstring_from_cstr(" ");
            scc_vec_push(tok_buffer, tok);
            continue;
        }

        if (tok.type == SCC_TOK_SHARP) {
            // # stringify
            scc_lexer_tok_drop(&tok);
            int right_idx = got_right_non_blank(i, &macro->replaces);
            if (right_idx >= (int)macro->replaces.size) {
                LOG_WARN("generate empty stringify");
                scc_cstring_free(&tok.lexeme);
                tok.lexeme = scc_cstring_from_cstr("");
                scc_vec_push(tok_buffer, tok);
                break;
            }
            int j = find_params(&scc_vec_at(macro->replaces, right_idx), macro);
            Assert(j != -1 && j < (int)scc_vec_size(splited_params));

            tok = stringify_argument(&scc_vec_at(splited_params, j));
            scc_vec_push(tok_buffer, tok);
            i = right_idx;
            continue;
        } else if (tok.type == SCC_TOK_SHARP_SHARP) {
            // ## contact
            scc_lexer_tok_drop(&tok);
            int left_idx = got_left_non_blank(i, &macro->replaces);
            int right_idx = got_right_non_blank(i, &macro->replaces);

            if (left_idx < 0 ||
                right_idx >= (int)scc_vec_size(macro->replaces)) {
                LOG_FATAL("Invalid ## operator");
            }
            while ((int)i++ < right_idx) {
                scc_lexer_tok_drop(&scc_vec_pop(tok_buffer));
            }

            scc_lexer_tok_t *left_tok = &scc_vec_at(macro->replaces, left_idx);
            scc_lexer_tok_t *right_tok =
                &scc_vec_at(macro->replaces, right_idx);

            if (left_tok->type == SCC_TOK_COMMA &&
                scc_strcmp(scc_cstring_as_cstr(&(right_tok->lexeme)),
                           "__VA_ARGS__") == 0) {
                // GNU 扩展：处理逗号删除
                int right_param_idx = find_params(right_tok, macro);
                Assert(right_param_idx != -1);
                scc_lexer_tok_vec_t right_vec =
                    scc_vec_at(expanded_params, right_param_idx);
                if (scc_vec_size(right_vec) != 0) {
                    // 可变参数非空：输出逗号副本，然后输出右侧参数的展开
                    scc_lexer_tok_t comma_tok = scc_lexer_tok_copy(left_tok);
                    scc_vec_push(tok_buffer, comma_tok);
                }
                scc_vec_foreach(right_vec, k) {
                    scc_lexer_tok_t tok =
                        scc_lexer_tok_copy(&scc_vec_at(right_vec, k));
                    scc_vec_push(tok_buffer, tok);
                }
                i = right_idx;
                continue;
            }

            int idx;
            idx = find_params(left_tok, macro);
            scc_lexer_tok_vec_t left_vec;
            if (idx != -1) {
                Assert(idx < (int)scc_vec_size(splited_params));
                left_vec = scc_vec_at(splited_params, idx);
            } else {
                scc_vec_init(left_vec);
                scc_vec_push(left_vec, scc_lexer_tok_copy(left_tok));
            }

            idx = find_params(right_tok, macro);
            scc_lexer_tok_vec_t right_vec;
            if (idx != -1) {
                Assert(idx < (int)scc_vec_size(splited_params));
                right_vec = scc_vec_at(splited_params, idx);
            } else {
                scc_vec_init(right_vec);
                scc_vec_push(right_vec, scc_lexer_tok_copy(right_tok));
            }

            scc_lexer_tok_t *left =
                scc_vec_size(left_vec)
                    ? &scc_vec_at(left_vec, scc_vec_size(left_vec) - 1)
                    : null;
            scc_lexer_tok_t *right =
                scc_vec_size(right_vec) ? &scc_vec_at(right_vec, 0) : null;

            scc_vec_foreach(left_vec, k) {
                if (k + 1 >= scc_vec_size(left_vec)) {
                    continue;
                }
                scc_lexer_tok_t tok =
                    scc_lexer_tok_copy(&scc_vec_at(left_vec, k));
                scc_vec_push(tok_buffer, tok);
            }
            scc_lexer_tok_t concate_tok = concatenate_tokens(left, right);
            if (concate_tok.type == SCC_TOK_UNKNOWN) {
                LOG_FATAL("Invalid ## token");
            }
            scc_vec_push(tok_buffer, concate_tok);
            scc_vec_foreach(right_vec, k) {
                if (k == 0) {
                    continue;
                }
                scc_lexer_tok_t tok =
                    scc_lexer_tok_copy(&scc_vec_at(right_vec, k));
                scc_vec_push(tok_buffer, tok);
            }
            i = right_idx;
            continue;
        } else {
            int j = find_params(&tok, macro);
            if (j != -1) {
                Assert(j < (int)scc_vec_size(expanded_params));
                scc_lexer_tok_vec_t expanded_param =
                    scc_vec_at(expanded_params, j);
                scc_lexer_tok_drop(&tok);
                scc_vec_foreach(expanded_param, k) {
                    tok = scc_lexer_tok_copy(&scc_vec_at(expanded_param, k));
                    scc_vec_push(tok_buffer, tok);
                }
                continue;
            }
        }
        scc_vec_push(tok_buffer, tok);
    }
    expanded_params_free(&splited_params);
    expanded_params_free(&expanded_params);

    rescan(expand_ctx, macro, &tok_buffer);
}

static inline void expand_object_macro(scc_pproc_expand_t *expand_ctx,
                                       const scc_pproc_macro_t *macro) {
    scc_lexer_tok_vec_t tok_buffer;
    scc_vec_init(tok_buffer);

    scc_vec_foreach(macro->replaces, i) {
        scc_lexer_tok_t tok =
            scc_lexer_tok_copy(&scc_vec_at(macro->replaces, i));
        if (tok.type == SCC_TOK_BLANK) {
            scc_cstring_free(&tok.lexeme);
            tok.lexeme = scc_cstring_from_cstr(" ");
        } else if (tok.type == SCC_TOK_SHARP_SHARP) {
            // ## contact
            int left_idx = got_left_non_blank(i, &macro->replaces);
            int right_idx = got_right_non_blank(i, &macro->replaces);

            if (left_idx < 0 ||
                right_idx >= (int)scc_vec_size(macro->replaces)) {
                LOG_FATAL("Invalid ## operator");
            }
            scc_lexer_tok_t *left = &scc_vec_at(macro->replaces, left_idx);
            scc_lexer_tok_t *right = &scc_vec_at(macro->replaces, right_idx);

            scc_lexer_tok_t concate_tok = concatenate_tokens(left, right);
            while ((int)i++ < right_idx) {
                scc_lexer_tok_drop(&scc_vec_pop(tok_buffer));
            }
            if (concate_tok.type == SCC_TOK_UNKNOWN) {
                LOG_FATAL("Invalid ## token");
            }
            scc_vec_push(tok_buffer, concate_tok);
            i = right_idx;
            continue;
        }
        scc_vec_push(tok_buffer, tok);
    }

    rescan(expand_ctx, macro, &tok_buffer);
}

void scc_pproc_expand_macro(scc_pproc_expand_t *expand_ctx) {
    int ok;
    scc_lexer_tok_t tok;
    while (1) {
        scc_ring_next_consume(*expand_ctx->input, tok, ok);
        if (!ok) {
            return;
        }
        if (tok.type != SCC_TOK_IDENT) {
            scc_vec_push(expand_ctx->output, tok);
            continue;
        }

        if (expand_ctx->need_parse_defined &&
            scc_strcmp(scc_cstring_as_cstr(&tok.lexeme), "defined") == 0) {
            scc_lexer_tok_t next_tok = {0};
            if (scc_lexer_next_non_blank(expand_ctx->input, &next_tok) ==
                false) {
                SCC_ERROR(tok.loc, "Unexpected before defined EOF");
                scc_lexer_tok_drop(&tok);
            }
            scc_lexer_tok_drop(&tok);
            if (next_tok.type == SCC_TOK_L_PAREN) {
                scc_lexer_tok_drop(&next_tok);
                scc_lexer_next_non_blank(expand_ctx->input, &next_tok);
                if (scc_get_tok_subtype(next_tok.type) !=
                    SCC_TOK_SUBTYPE_IDENTIFIER) {
                    SCC_ERROR(next_tok.loc,
                              "Expected identifier before defined");
                    scc_lexer_tok_drop(&next_tok);
                }

                if (scc_pproc_macro_table_get(expand_ctx->macro_table,
                                              &next_tok.lexeme) == null) {
                    scc_lexer_gen_number_false(&tok);
                } else {
                    scc_lexer_gen_number_true(&tok);
                }
                scc_lexer_tok_drop(&next_tok);
                scc_vec_push(expand_ctx->output, tok);

                if (scc_lexer_next_non_blank(expand_ctx->input, &next_tok)) {
                    if (next_tok.type == SCC_TOK_R_PAREN) {
                        scc_lexer_tok_drop(&next_tok);
                        break;
                    } else {
                        SCC_ERROR(next_tok.loc, "Expected ')'");
                        scc_lexer_tok_drop(&next_tok);
                    }
                }
            } else if (scc_get_tok_subtype(next_tok.type) ==
                       SCC_TOK_SUBTYPE_IDENTIFIER) {
                if (scc_pproc_macro_table_get(expand_ctx->macro_table,
                                              &next_tok.lexeme) == null) {
                    scc_lexer_gen_number_false(&tok);
                } else {
                    scc_lexer_gen_number_true(&tok);
                }
                scc_lexer_tok_drop(&next_tok);
                scc_vec_push(expand_ctx->output, tok);
            }
            continue;
        }
        // maybe expanded
        scc_pproc_macro_t *macro =
            scc_pproc_macro_table_get(expand_ctx->macro_table, &tok.lexeme);

        if (macro == null ||
            scc_pproc_macro_table_get(expand_ctx->expanded_set, &macro->name)) {
            scc_vec_push(expand_ctx->output, tok);
            continue;
        }
        expand_ctx->need_rescan = true;

        if (macro->type == SCC_PP_MACRO_OBJECT) {
            expand_object_macro(expand_ctx, macro);
        } else if (macro->type == SCC_PP_MACRO_FUNCTION) {
            scc_lexer_tok_t expect_tok;
            scc_ring_peek(*expand_ctx->input, expect_tok, ok);
            if (ok == false || expect_tok.type != SCC_TOK_L_PAREN) {
                scc_vec_push(expand_ctx->output, tok);
                continue;
            }

            expand_function_macro(expand_ctx, macro);
        } else {
            UNREACHABLE();
        }
    }
    if (expand_ctx->need_rescan) {
        expand_ctx->need_rescan = false;
        scc_pproc_expand_t rescan_ctx;
        scc_lexer_tok_ring_t ring =
            scc_lexer_array_to_ring(&expand_ctx->output);
        scc_copy_expand(expand_ctx, &rescan_ctx, &ring);
        scc_pproc_expand_macro(&rescan_ctx);
        scc_ring_free(ring);
        expand_ctx->output = rescan_ctx.output;
    }
}
