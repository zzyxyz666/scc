#include <scc_pproc.h>

typedef struct {

} scc_expand_t;

void scc_pproc_expand_macro(scc_pproc_t *pp, const scc_pp_macro_t *macro) {
    if (macro->type == SCC_PP_MACRO_NONE) {
        UNREACHABLE();
    }

    if (macro->type == SCC_PP_MACRO_OBJECT) {
        scc_vec_foreach(macro->replaces, i) {
            scc_lexer_tok_t tok = scc_vec_at(macro->replaces, i);
            if (tok.type == SCC_TOK_BLANK) {
                tok.lexeme = scc_cstring_from_cstr(" ");
            } else {
                tok.lexeme = scc_cstring_copy(&tok.lexeme);
            }
            scc_vec_push(pp->cache, tok);
        }
        pp->cache_pos = 0;
        return;
    }
    Assert(macro->type == SCC_PP_MACRO_FUNCTION);
    // Check params match
    scc_pproc_macro_list_t args;
    scc_pproc_parse_macro_arguments(pp, &args);
    scc_vec_foreach(args, i) {}
    scc_vec_foreach(macro->params, i) {}
    scc_vec_foreach(macro->replaces, i) {}
}
