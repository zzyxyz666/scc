#ifndef __SCC_PPROC_EXPAND_H__
#define __SCC_PPROC_EXPAND_H__

#include <pproc_macro.h>
#include <scc_core.h>
#include <scc_core_ring.h>
#include <scc_lexer.h>

typedef struct {
    scc_pproc_macro_table_t *macro_table;
    scc_pproc_macro_table_t *expanded_set;
    scc_lexer_tok_ring_t *input;
    scc_lexer_tok_vec_t output;
    scc_pos_t call_pos;
    cbool need_rescan;
    cbool need_parse_defined;
    cbool need_keep_org_pos;
} scc_pproc_expand_t;

static inline scc_lexer_tok_ring_t
scc_lexer_array_to_ring(scc_lexer_tok_vec_t *move_array) {
    scc_lexer_tok_ring_t ret;
    scc_ring_by_buffer(ret, move_array->data, move_array->size);
    scc_vec_init(*move_array);
    return ret;
}

void scc_pproc_expand_macro(scc_pproc_expand_t *expand_ctx);
void scc_pproc_expand_by_src(scc_pproc_macro_table_t *macro_table,
                             scc_lexer_tok_ring_t *input,
                             scc_lexer_tok_ring_t *output,
                             const scc_pproc_macro_t *macro,
                             cbool need_keep_org_pos);
void scc_pproc_expand_by_vec(scc_pproc_macro_table_t *macro_table,
                             scc_lexer_tok_vec_t *input,
                             scc_lexer_tok_vec_t *output,
                             cbool need_parse_defined, cbool need_keep_org_pos);

#endif /* __SCC_PPROC_EXPAND_H__ */
