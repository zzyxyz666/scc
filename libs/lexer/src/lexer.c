/**
 * 仿照LCCompiler的词法分析部分
 *
 * 如下为LCC的README in 2025.2
This hierarchy is the distribution for lcc version 4.2.

lcc version 3.x is described in the book "A Retargetable C Compiler:
Design and Implementation" (Addison-Wesley, 1995, ISBN 0-8053-1670-1).
There are significant differences between 3.x and 4.x, most notably in
the intermediate code. For details, see
https://drh.github.io/lcc/documents/interface4.pdf.

VERSION 4.2 IS INCOMPATIBLE WITH EARLIER VERSIONS OF LCC. DO NOT
UNLOAD THIS DISTRIBUTION ON TOP OF A 3.X DISTRIBUTION.

LCC is a C89 ("ANSI C") compiler designed to be highly retargetable.

LOG describes the changes since the last release.

CPYRIGHT describes the conditions under you can use, copy, modify, and
distribute lcc or works derived from lcc.

doc/install.html is an HTML file that gives a complete description of
the distribution and installation instructions.

Chris Fraser / cwf@aya.yale.edu
David Hanson / drh@drhanson.net
 */
#include <lex_parser.h>
#include <lexer.h>
#include <lexer_log.h>

static const struct {
    const char *name;
    ckeyword_t std_type;
    token_type_t tok;
} keywords[] = {
#define X(name, subtype, tok, std_type, ...) {#name, std_type, tok},
    KEYWORD_TABLE
#undef X
};

// by using binary search to find the keyword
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

void lexer_init(smcc_lexer_t *lexer, core_probe_stream_t *stream) {
    lexer->stream = stream;
    lexer->pos = core_pos_init();
    // FIXME
    lexer->pos.name = cstring_from_cstr(cstring_as_cstr(&stream->name));
}

#define set_err_token(token) ((token)->type = TOKEN_UNKNOWN)

static void parse_line(smcc_lexer_t *lexer, lexer_tok_t *token) {
    token->loc = lexer->pos;
    core_probe_stream_t *stream = lexer->stream;
    core_probe_stream_reset(stream);
    int ch = core_probe_stream_next(stream);

    usize n;
    cstring_t str = cstring_new();

    if (ch == core_stream_eof) {
        LEX_WARN("Unexpected EOF at begin");
        goto ERR;
    } else if (ch != '#') {
        LEX_WARN("Unexpected character '%c' at begin", ch);
        goto ERR;
    }

    const char line[] = "line";

    for (int i = 0; i < (int)sizeof(line); i++) {
        ch = core_probe_stream_consume(stream);
        core_pos_next(&lexer->pos);
        if (ch != line[i]) {
            LEX_WARN("Maroc does not support in lexer rather in preprocessor, "
                     "it will be ignored");
            goto SKIP_LINE;
        }
    }

    if (lex_parse_number(lexer->stream, &lexer->pos, &n) == false) {
        LEX_ERROR("Invalid line number");
        goto SKIP_LINE;
    }

    if (core_probe_stream_consume(stream) != ' ') {
        lex_parse_skip_line(lexer->stream, &lexer->pos);
        token->loc.line = token->value.n;
    }

    if (core_probe_stream_next(stream) != '"') {
        LEX_ERROR("Invalid `#` line");
        goto SKIP_LINE;
    }
    if (lex_parse_string(lexer->stream, &lexer->pos, &str) == false) {
        LEX_ERROR("Invalid filename");
        goto SKIP_LINE;
    }

    lex_parse_skip_line(lexer->stream, &lexer->pos);
    token->loc.line = n;
    // FIXME memory leak
    token->loc.name = cstring_from_cstr(cstring_as_cstr(&str));
    cstring_free(&str);
    return;
SKIP_LINE:
    lex_parse_skip_line(lexer->stream, &lexer->pos);
ERR:
    set_err_token(token);
    cstring_free(&str);
}

// /zh/c/language/operator_arithmetic.html
void lexer_get_token(smcc_lexer_t *lexer, lexer_tok_t *token) {
    token->loc = lexer->pos;
    token->type = TOKEN_UNKNOWN;
    core_probe_stream_t *stream = lexer->stream;

    core_probe_stream_reset(stream);
    token_type_t type = TOKEN_UNKNOWN;
    int ch = core_probe_stream_next(stream);

    // once step
    switch (ch) {
    case '=':
        switch (core_probe_stream_next(stream)) {
        case '=':
            type = TOKEN_EQ;
            goto double_char;
        default:
            core_probe_stream_reset(stream), type = TOKEN_ASSIGN;
            break;
        }
        break;
    case '+':
        switch (core_probe_stream_next(stream)) {
        case '+':
            type = TOKEN_ADD_ADD;
            goto double_char;
        case '=':
            type = TOKEN_ASSIGN_ADD;
            goto double_char;
        default:
            core_probe_stream_reset(stream), type = TOKEN_ADD;
            break;
        }
        break;
    case '-':
        switch (core_probe_stream_next(stream)) {
        case '-':
            type = TOKEN_SUB_SUB;
            goto double_char;
        case '=':
            type = TOKEN_ASSIGN_SUB;
            goto double_char;
        case '>':
            type = TOKEN_DEREF;
            goto double_char;
        default:
            core_probe_stream_reset(stream), type = TOKEN_SUB;
            break;
        }
        break;
    case '*':
        switch (core_probe_stream_next(stream)) {
        case '=':
            type = TOKEN_ASSIGN_MUL;
            goto double_char;
        default:
            core_probe_stream_reset(stream), type = TOKEN_MUL;
            break;
        }
        break;
    case '/':
        switch (core_probe_stream_next(stream)) {
        case '=':
            type = TOKEN_ASSIGN_DIV;
            goto double_char;
        case '/':
            lex_parse_skip_line(lexer->stream, &lexer->pos);
            token->type = TOKEN_LINE_COMMENT;
            goto END;
        case '*':
            lex_parse_skip_block_comment(lexer->stream, &lexer->pos);
            token->type = TOKEN_BLOCK_COMMENT;
            goto END;
        default:
            core_probe_stream_reset(stream), type = TOKEN_DIV;
            break;
        }
        break;
    case '%':
        switch (core_probe_stream_next(stream)) {
        case '=':
            type = TOKEN_ASSIGN_MOD;
            goto double_char;
        default:
            core_probe_stream_reset(stream), type = TOKEN_MOD;
            break;
        }
        break;
    case '&':
        switch (core_probe_stream_next(stream)) {
        case '&':
            type = TOKEN_AND_AND;
            goto double_char;
        case '=':
            type = TOKEN_ASSIGN_AND;
            goto double_char;
        default:
            core_probe_stream_reset(stream), type = TOKEN_AND;
            break;
        }
        break;
    case '|':
        switch (core_probe_stream_next(stream)) {
        case '|':
            type = TOKEN_OR_OR;
            goto double_char;
        case '=':
            type = TOKEN_ASSIGN_OR;
            goto double_char;
        default:
            core_probe_stream_reset(stream), type = TOKEN_OR;
            break;
        }
        break;
    case '^':
        switch (core_probe_stream_next(stream)) {
        case '=':
            type = TOKEN_ASSIGN_XOR;
            goto double_char;
        default:
            core_probe_stream_reset(stream), type = TOKEN_XOR;
            break;
        }
        break;
    case '<':
        switch (core_probe_stream_next(stream)) {
        case '=':
            type = TOKEN_LE;
            goto double_char;
        case '<': {
            if (core_probe_stream_next(stream) == '=') {
                type = TOKEN_ASSIGN_L_SH;
                goto triple_char;
            } else {
                type = TOKEN_L_SH;
                goto double_char;
            }
            break;
        }
        default:
            core_probe_stream_reset(stream), type = TOKEN_LT;
            break;
        }
        break;
    case '>':
        switch (core_probe_stream_next(stream)) {
        case '=':
            type = TOKEN_GE;
            goto double_char;
        case '>': {
            if (core_probe_stream_next(stream) == '=') {
                type = TOKEN_ASSIGN_R_SH;
                goto triple_char;
            } else {
                type = TOKEN_R_SH;
                goto double_char;
            }
            break;
        }
        default:
            core_probe_stream_reset(stream), type = TOKEN_GT;
            break;
        }
        break;
    case '~':
        type = TOKEN_BIT_NOT;
        break;
    case '!':
        switch (core_probe_stream_next(stream)) {
        case '=':
            type = TOKEN_NEQ;
            goto double_char;
        default:
            core_probe_stream_reset(stream), type = TOKEN_NOT;
            break;
        }
        break;
    case '[':
        type = TOKEN_L_BRACKET;
        break;
    case ']':
        type = TOKEN_R_BRACKET;
        break;
    case '(':
        type = TOKEN_L_PAREN;
        break;
    case ')':
        type = TOKEN_R_PAREN;
        break;
    case '{':
        type = TOKEN_L_BRACE;
        break;
    case '}':
        type = TOKEN_R_BRACE;
        break;
    case ';':
        type = TOKEN_SEMICOLON;
        break;
    case ',':
        type = TOKEN_COMMA;
        break;
    case ':':
        type = TOKEN_COLON;
        break;
    case '.':
        if (core_probe_stream_next(stream) == '.' &&
            core_probe_stream_next(stream) == '.') {
            type = TOKEN_ELLIPSIS;
            goto triple_char;
        }
        type = TOKEN_DOT;
        break;
    case '?':
        type = TOKEN_COND;
        break;
    case '\v':
    case '\f':
    case ' ':
    case '\t':
        type = TOKEN_BLANK;
        break;
    case '\r':
    case '\n':
        lex_parse_skip_endline(lexer->stream, &lexer->pos);
        token->type = TOKEN_BLANK;
        goto END;
    case '#':
        parse_line(lexer, token);
        token->type = TOKEN_BLANK;
        goto END;
    case '\0':
    case core_stream_eof:
        // EOF
        type = TOKEN_EOF;
        break;
    case '\'': {
        token->loc = lexer->pos;
        token->type = TOKEN_CHAR_LITERAL;
        int ch = lex_parse_char(lexer->stream, &lexer->pos);
        if (ch == core_stream_eof) {
            LEX_ERROR("Unexpected character literal");
            token->type = TOKEN_UNKNOWN;
        } else {
            token->value.ch = ch;
        }
        goto END;
    }
    case '"': {
        token->loc = lexer->pos;
        token->type = TOKEN_STRING_LITERAL;
        cstring_t output = cstring_new();
        if (lex_parse_string(lexer->stream, &lexer->pos, &output) == true) {
            token->value.cstr.data = cstring_as_cstr(&output);
            token->value.cstr.len = cstring_len(&output);
        } else {
            LEX_ERROR("Unexpected string literal");
            token->type = TOKEN_UNKNOWN;
        }

        goto END;
    }
        /* clang-format off */
    case '0': case '1': case '2': case '3': case '4':
    case '5': case '6': case '7': case '8': case '9':
        /* clang-format on */
        token->loc = lexer->pos;
        token->type = TOKEN_INT_LITERAL;
        usize output;
        if (lex_parse_number(lexer->stream, &lexer->pos, &output) == true) {
            token->value.n = output;
        } else {
            LEX_ERROR("Unexpected number literal");
            token->type = TOKEN_UNKNOWN;
        }
        goto END;
        /* clang-format off */
    case 'a': case 'b': case 'c': case 'd': case 'e': case 'f': case 'g':
    case 'h': case 'i': case 'j': case 'k': case 'l': case 'm': case 'n':
    case 'o': case 'p': case 'q': case 'r': case 's': case 't': case 'u':
    case 'v': case 'w': case 'x': case 'y': case 'z':
    case 'A': case 'B': case 'C': case 'D': case 'E': case 'F': case 'G':
    case 'H': case 'I': case 'J': case 'K': case 'L': case 'M': case 'N':
    case 'O': case 'P': case 'Q': case 'R': case 'S': case 'T': case 'U':
    case 'V': case 'W': case 'X': case 'Y': case 'Z': case '_':
        /* clang-format on */
        cstring_t str = cstring_new();
        cbool ret = lex_parse_identifier(lexer->stream, &lexer->pos, &str);
        Assert(ret == true);

        int res = keyword_cmp(cstring_as_cstr(&str), cstring_len(&str));
        if (res == -1) {
            token->value.cstr.data = (char *)cstring_as_cstr(&str);
            token->value.cstr.len = cstring_len(&str);
            type = TOKEN_IDENT;
        } else {
            cstring_free(&str);
            type = keywords[res].tok;
        }
        token->type = type;
        goto END;
    default:
        LEX_ERROR("unsupport char in sourse code `%c`", ch);
        break;
    }
    goto once_char;
triple_char:
    core_probe_stream_consume(stream);
    core_pos_next(&lexer->pos);
double_char:
    core_probe_stream_consume(stream);
    core_pos_next(&lexer->pos);
once_char:
    core_probe_stream_consume(stream);
    core_pos_next(&lexer->pos);
    token->type = type;
END:
    LEX_DEBUG("get token `%s` in %s:%d:%d", get_tok_name(token->type),
              token->loc.name, token->loc.line, token->loc.column);
}

// lexer_get_token maybe got invalid (with parser)
void lexer_get_valid_token(smcc_lexer_t *lexer, lexer_tok_t *token) {
    token_subtype_t type;
    do {
        lexer_get_token(lexer, token);
        type = get_tok_subtype(token->type);
        AssertFmt(type != TK_BASIC_INVALID, "Invalid token: `%s` at %s:%d:%d",
                  get_tok_name(token->type), token->loc.name, token->loc.line,
                  token->loc.col);
        Assert(type != TK_BASIC_INVALID);
    } while (type == TK_BASIC_EMPTYSPACE || type == TK_BASIC_COMMENT);
}
