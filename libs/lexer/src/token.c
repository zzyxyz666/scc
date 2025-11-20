#include <lexer_token.h>

// 生成字符串映射（根据需求选择#str或#name）
static const char* token_strings[] = {
    #define X(str, subtype, tok) [tok] = #str,
    TOKEN_TABLE
    #undef X

    #define X(str, subtype, tok, std) [tok] = #str,
    KEYWORD_TABLE
    #undef X
};

static token_subtype_t token_subtypes[] = {
    #define X(str, subtype, tok) [tok] = subtype,
    TOKEN_TABLE
    #undef X

    #define X(str, subtype, tok, std) [tok] = subtype,
    KEYWORD_TABLE
    #undef X
};

token_subtype_t get_tok_subtype(token_type_t type) {
    return token_subtypes[type];
}

const char* get_tok_name(token_type_t type) {
    return token_strings[type];
}
