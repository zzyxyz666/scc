#include <scc_pproc.h>

static int pproc_next(scc_pproc_t *pp, scc_lexer_tok_t *out) {
    scc_lexer_tok_ring_t *stream = pp->cur_ring;
    scc_lexer_tok_t tok = {0};
    int ok = 0;
CONTINUE:
    if (scc_vec_size(pp->cache)) {
        // use cache?
        *out = scc_vec_at(pp->cache, pp->cache_pos);
        pp->cache_pos++;
        if (pp->cache_pos == scc_vec_size(pp->cache)) {
            pp->cache_pos = 0;
            scc_vec_free(pp->cache);
        }
        return true;
    }
    scc_ring_peek(*stream, tok, ok);
    if (tok.type == SCC_TOK_SHARP && tok.loc.col == 1) {
        // parse to #
        scc_pproc_handle_directive(pp);
        goto CONTINUE;
    } else if (tok.type == SCC_TOK_IDENT) {
        // maybe expanded
        scc_pp_macro_t *macro =
            scc_pp_macro_table_get(&pp->macro_table, &tok.lexeme);
        scc_ring_next_consume(*stream, *out, ok);
        if (macro == null) {
            return ok;
        }
        scc_pproc_expand_macro(pp, macro);
        goto CONTINUE;
    } else {
        // continue
        scc_ring_next_consume(*stream, *out, ok);
        return ok;
    }
    return false;
}

void scc_pproc_init(scc_pproc_t *pp, scc_lexer_tok_ring_t *input) {
    Assert(pp != null && input != null);
    pp->cur_ring = input;
    scc_pp_marco_table_init(&pp->macro_table);
    scc_vec_init(pp->if_stack);
    scc_vec_init(pp->file_stack);
    scc_vec_init(pp->cache);
    pp->cache_pos = 0;
}

static cbool fill_token(scc_lexer_tok_t *tok, void *userdata) {
    scc_pproc_t *pp = userdata;
    return pproc_next(pp, tok);
}

scc_lexer_tok_ring_t *scc_pproc_to_ring(scc_pproc_t *pp, int ring_size) {
    scc_ring_init(pp->ring, ring_size, fill_token, pp);
    pp->ring_ref_count++;
    return &pp->ring;
}

// 销毁预处理器
void scc_pproc_drop(scc_pproc_t *pp) {
    if (pp == null)
        return;
    scc_lexer_drop_ring(pp->cur_ring);
    scc_pp_macro_table_drop(&pp->macro_table);
}
