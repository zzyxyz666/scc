#ifndef __SCC_PP_TOKEN_H__
#define __SCC_PP_TOKEN_H__

/* clang-format off */
/// https://cppreference.cn/w/c/preprocessor
#define SCC_PP_INST_TOKEN \
    X(define    , SCC_PP_STD, SCC_PP_TOK_DEFINE     ) \
    X(elif      , SCC_PP_STD, SCC_PP_TOK_ELIF       ) \
    X(elifdef   , SCC_PP_STD, SCC_PP_TOK_ELIFDEF    ) \
    X(elifndef  , SCC_PP_STD, SCC_PP_TOK_ELIFNDEF   ) \
    X(else      , SCC_PP_STD, SCC_PP_TOK_ELSE       ) \
    X(embed     , SCC_PP_STD, SCC_PP_TOK_EMBED      ) \
    X(endif     , SCC_PP_STD, SCC_PP_TOK_ENDIF      ) \
    X(error     , SCC_PP_STD, SCC_PP_TOK_ERROR      ) \
    X(if        , SCC_PP_STD, SCC_PP_TOK_IF         ) \
    X(ifdef     , SCC_PP_C23, SCC_PP_TOK_IFDEF      ) \
    X(ifndef    , SCC_PP_STD, SCC_PP_TOK_IFNDEF     ) \
    X(include   , SCC_PP_STD, SCC_PP_TOK_INCLUDE    ) \
    X(line      , SCC_PP_C23, SCC_PP_TOK_LINE       ) \
    X(pragma    , SCC_PP_STD, SCC_PP_TOK_PRAGMA     ) \
    X(undef     , SCC_PP_C23, SCC_PP_TOK_UNDEF      ) \
    X(warning   , SCC_PP_STD, SCC_PP_TOK_WARNING    ) \
    // END
/* clang-format on */

#define X(name, type, tok) tok,
typedef enum scc_pp_token { SCC_PP_INST_TOKEN } scc_pp_token_t;
#undef X

#endif /* __SCC_PP_TOKEN_H__ */
