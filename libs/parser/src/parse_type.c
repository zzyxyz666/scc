/*
6.7.6 Type names
Syntax

type-name:
    specifier-qualifier-list abstract-declarator(opt)
abstract-declarator:
    pointer
    pointer(opt) direct-abstract-declarator
direct-abstract-declarator:
    ( abstract-declarator )
    direct-abstract-declarator(opt) [ type-qualifier-list(opt)
        assignment-expression(opt) ]
    direct-abstract-declarator(opt) [ static type-qualifier-list(opt)
        assignment-expression ]
    direct-abstract-declarator(opt) [ type-qualifier-list static
        assignment-expression ]
    direct-abstract-declarator(opt) [ * ]
    direct-abstract-declarator(opt) ( parameter-type-list(opt) )

EXAMPLE The constructions
(a) int
(b) int *
(c) int *[3]
(d) int (*)[3]
(e) int (*)[*]
(f) int *()
(g) int (*)(void)
(h) int (*const [])(unsigned int, ...)

(6.7.2)
    type-specifier:
        void
        char
        short
        int
        long
        float
        double
        signed
        unsigned
        _Bool
        _Complex
        struct-or-union-specifier
        enum-specifier
        typedef-name
(6.7.2.1)
    struct-or-union-specifier:
        struct-or-union identifier(opt) { struct-declaration-list }
        struct-or-union identifier
(6.7.2.1)
    struct-or-union:
        struct
        union
(6.7.2.1)
    struct-declaration-list:
        struct-declaration
        struct-declaration-list struct-declaration
(6.7.2.1)
    struct-declaration:
        specifier-qualifier-list struct-declarator-list ;
(6.7.2.1)
    specifier-qualifier-list:
        type-specifier specifier-qualifier-list(opt)
        type-qualifier specifier-qualifier-list(opt)
(6.7.2.1)
    struct-declarator-list:
        struct-declarator
        struct-declarator-list , struct-declarator
(6.7.2.1)
    struct-declarator:
        declarator
        declarator(opt) : constant-expression
(6.7.2.2)
    enum-specifier:
        enum identifier(opt) { enumerator-list }
        enum identifier(opt) { enumerator-list , }
        enum identifier
(6.7.2.2)
    enumerator-list:
        enumerator
        enumerator-list , enumerator
(6.7.2.2)
    enumerator:
        enumeration-constant
        enumeration-constant = constant-expression
(6.7.3)
    type-qualifier:
        const
        restrict
        volatile

(6.7.5) declarator:
    pointer(opt) direct-declarator
(6.7.5) direct-declarator:
    identifier
    ( declarator )
    direct-declarator [ type-qualifier-list(opt)
        assignment-expression(opt) ]
    direct-declarator [ static type-qualifier-list(opt)
        assignment-expression ]
    direct-declarator [ type-qualifier-list static
        assignment-expression ]
    direct-declarator [ type-qualifier-list(opt) * ]
    direct-declarator ( parameter-type-list )
    direct-declarator ( identifier-list(opt) )
(6.7.5) pointer:
    * type-qualifier-list(opt)
    * type-qualifier-list(opt) pointer
(6.7.5) type-qualifier-list:
    type-qualifier
    type-qualifier-list type-qualifier
(6.7.5) parameter-type-list:
    parameter-list
    parameter-list , ...
(6.7.5) parameter-list:
    parameter-declaration
    parameter-list , parameter-declaration
(6.7.5) parameter-declaration:
    declaration-specifiers declarator
    declaration-specifiers abstract-declarator(opt)
(6.7.5) identifier-list:
    identifier
    identifier-list , identifier
(6.7.6) type-name:
    specifier-qualifier-list abstract-declarator(opt)
(6.7.6) abstract-declarator:
    pointer
    pointer(opt) direct-abstract-declarator
(6.7.6) direct-abstract-declarator:
    ( abstract-declarator )
    direct-abstract-declarator(opt) [ type-qualifier-list (opt)
        assignment-expression(opt) ]
    direct-abstract-declarator(opt) [ static type-qualifier-list(opt)
        assignment-expression ]
    direct-abstract-declarator(opt) [ type-qualifier-list static
        assignment-expression ]
    direct-abstract-declarator(opt) [ * ]
    direct-abstract-declarator(opt) ( parameter-type-list(opt) )
(6.7.7) typedef-name:
    identifier
(6.7.8) initializer:
    assignment-expression
    { initializer-list }
    { initializer-list , }
(6.7.8) initializer-list:
    designation(opt) initializer
    initializer-list , designation(opt) initializer
(6.7.8) designation:
    designator-list =
(6.7.8) designator-list:
    designator
    designator-list designator
(6.7.8) designator:
    [ constant-expression ]
    . identifier
*/
#include <scc_parser_log.h>

#include <parser_utils.h>
#include <scc_parse_type.h>
#include <scc_parser.h>

static scc_ast_qual_type_t *
parse_declarator(scc_parser_t *parser, scc_ast_qual_type_t *base,
                 scc_ast_qual_type_t **delay_pointee_ptr,
                 scc_lexer_tok_t *tok_ident);
static scc_ast_qual_type_t *
parse_direct_declarator(scc_parser_t *parser, scc_ast_qual_type_t *base,
                        scc_ast_qual_type_t **delay_pointee_ptr,
                        scc_lexer_tok_t *tok_ident);
static scc_ast_qual_type_t *
parse_abstract_declarator(scc_parser_t *parser, scc_ast_qual_type_t *base,
                          scc_ast_qual_type_t **delay_pointee_ptr);
static scc_ast_qual_type_t *
parse_direct_abstract_declarator(scc_parser_t *parser,
                                 scc_ast_qual_type_t *base,
                                 scc_ast_qual_type_t **delay_pointee_ptr);

/**
 * @brief 判断 token 是否为声明说明符的开始
 *
 * 声明说明符可以是：
 * - 存储类说明符 (typedef, extern, static, auto, register)
 * - 类型说明符 (void, char, int, float, struct, union, enum 等)
 * - 类型限定符 (const, volatile, restrict, atomic)
 * - 函数说明符 (inline)
 */
cbool scc_parse_is_decl_specifier_start(scc_parser_t *parser) {
    LOG_TRACE("scc_parse_is_decl_specifier_start()");
    const scc_lexer_tok_t *tok_ptr = scc_parser_peek(parser);
    if (tok_ptr == nullptr) {
        return false;
    }
    switch (tok_ptr->type) {
    // 存储类说明符
    case SCC_TOK_TYPEDEF:
    case SCC_TOK_EXTERN:
    case SCC_TOK_STATIC:
    case SCC_TOK_AUTO:
    case SCC_TOK_REGISTER:
    // 类型说明符
    case SCC_TOK_VOID:
    case SCC_TOK_CHAR:
    case SCC_TOK_SHORT:
    case SCC_TOK_INT:
    case SCC_TOK_LONG:
    case SCC_TOK_FLOAT:
    case SCC_TOK_DOUBLE:
    case SCC_TOK_SIGNED:
    case SCC_TOK_UNSIGNED:
    case SCC_TOK_BOOL:
    case SCC_TOK_COMPLEX:
    case SCC_TOK_STRUCT:
    case SCC_TOK_UNION:
    case SCC_TOK_ENUM:
    // 类型限定符
    case SCC_TOK_CONST:
    case SCC_TOK_VOLATILE:
    case SCC_TOK_RESTRICT:
    case SCC_TOK_ATOMIC:
    // 函数说明符
    case SCC_TOK_INLINE:
        return true;
    // typedef 名称(标识符也可能是类型说明符)
    case SCC_TOK_IDENT:
        return scc_parse_got_type(parser, scc_str_as_cstr(&tok_ptr->lexeme)) !=
               nullptr;
    default:
        return false;
    }
}

cbool scc_parse_is_type_specifier_start(scc_parser_t *parser) {
    LOG_TRACE("scc_parse_is_type_specifier_start()");
    const scc_lexer_tok_t *tok_ptr = scc_parser_peek(parser);
    if (tok_ptr == nullptr) {
        return false;
    }
    switch (tok_ptr->type) {
    case SCC_TOK_VOID:
    case SCC_TOK_CHAR:
    case SCC_TOK_SHORT:
    case SCC_TOK_INT:
    case SCC_TOK_LONG:
    case SCC_TOK_FLOAT:
    case SCC_TOK_DOUBLE:
    case SCC_TOK_SIGNED:
    case SCC_TOK_UNSIGNED:
    case SCC_TOK_BOOL:
    case SCC_TOK_COMPLEX:
    case SCC_TOK_STRUCT:
    case SCC_TOK_UNION:
    case SCC_TOK_ENUM:
        return true;
    // typedef 名称
    case SCC_TOK_IDENT:
        // 需要检查标识符是否在符号表中定义为 typedef
        return scc_parse_got_type(parser, scc_str_as_cstr(&tok_ptr->lexeme)) !=
               nullptr;
    default:
        return false;
    }
}

cbool scc_parse_is_type_qualifier_start(scc_parser_t *parser) {
    const scc_lexer_tok_t *tok_ptr = scc_parser_peek(parser);
    if (tok_ptr == nullptr) {
        return false;
    }
    switch (tok_ptr->type) {
    case SCC_TOK_CONST:
    case SCC_TOK_VOLATILE:
    case SCC_TOK_RESTRICT:
    case SCC_TOK_ATOMIC:
        return true;
    default:
        return false;
    }
}

cbool scc_parse_is_storage_class_start(scc_parser_t *parser) {
    const scc_lexer_tok_t *tok_ptr = scc_parser_peek(parser);
    if (tok_ptr == nullptr) {
        return false;
    }
    switch (tok_ptr->type) {
    case SCC_TOK_TYPEDEF:
    case SCC_TOK_EXTERN:
    case SCC_TOK_STATIC:
    case SCC_TOK_AUTO:
    case SCC_TOK_REGISTER:
        return true;
    default:
        return false;
    }
}

#define DUP_CHECK(expr)                                                        \
    do {                                                                       \
        if (expr)                                                              \
            goto duplicate_error;                                              \
        expr = true;                                                           \
    } while (0)

static scc_ast_decl_specifier_t
parse_type_qualifier_list(scc_parser_t *parser,
                          scc_ast_decl_specifier_t quals) {
    /*
    (6.7.3)
    type-qualifier:
        const
        restrict
        volatile
    (6.7.5)
    type-qualifier-list:
        type-qualifier
        type-qualifier-list type-qualifier
    */
    const scc_lexer_tok_t *tok_ptr = nullptr;
CONTINUE:
    tok_ptr = scc_parser_peek(parser);
    if (tok_ptr == nullptr) {
        return quals;
    }
    switch (tok_ptr->type) {
    case SCC_TOK_CONST:
        DUP_CHECK(quals.is_const);
        break;
    case SCC_TOK_RESTRICT:
        DUP_CHECK(quals.is_restrict);
        quals.is_restrict = true;
        break;
    case SCC_TOK_VOLATILE:
        DUP_CHECK(quals.is_volatile);
        break;
    default:
        return quals;
    }
    scc_parser_next_consume(parser, nullptr);
    goto CONTINUE;
duplicate_error:
    SCC_ERROR(scc_parser_got_current_pos(parser), "Duplicate type specifier");
    return quals;
}

static scc_ast_decl_specifier_t
parse_declaration_specifiers_list(scc_parser_t *parser,
                                  scc_ast_decl_specifier_t quals) {
    const scc_lexer_tok_t *tok_ptr = nullptr;
CONTINUE:
    tok_ptr = scc_parser_peek(parser);
    if (tok_ptr == nullptr) {
        return quals;
    }
    switch (tok_ptr->type) {
    case SCC_TOK_CONST:
        DUP_CHECK(quals.is_const);
        break;
    case SCC_TOK_RESTRICT:
        DUP_CHECK(quals.is_restrict);
        quals.is_restrict = true;
        break;
    case SCC_TOK_VOLATILE:
        DUP_CHECK(quals.is_volatile);
        break;
    case SCC_TOK_EXTERN:
        DUP_CHECK(quals.is_extern);
        break;
    case SCC_TOK_STATIC:
        DUP_CHECK(quals.is_static);
        break;
    case SCC_TOK_AUTO:
        DUP_CHECK(quals.is_auto);
        break;
    case SCC_TOK_REGISTER:
        DUP_CHECK(quals.is_register);
        break;
    case SCC_TOK_INLINE:
        DUP_CHECK(quals.is_inline);
        break;
    default:
        return quals;
    }
    scc_parser_next_consume(parser, nullptr);
    goto CONTINUE;
duplicate_error:
    SCC_ERROR(scc_parser_got_current_pos(parser), "Duplicate type specifier");
    return quals;
}

typedef struct {
    cbool is_void;
    cbool is_char;
    cbool is_short;
    cbool is_int;
    cbool is_long;
    cbool is_long_long;
    cbool is_float;
    cbool is_double;
    cbool is_bool;
    cbool is_complex;
    cbool is_signed;   // 显式 signed
    cbool is_unsigned; // 显式 unsigned

    // 以下用于 struct/union/enum/typedef-name
    scc_ast_qual_type_t *user_type; // 如果是用户定义类型，直接存储解析结果
} type_spec_info_t;

static cbool check_type_combinations(scc_parser_t *parser,
                                     type_spec_info_t *info) {
    // 基本类型不能同时出现多个（void, char, int, float, double, bool 互斥）
    int basic_count = info->is_void + info->is_char + info->is_int +
                      info->is_float + info->is_double + info->is_bool;
    if (basic_count > 1) {
        SCC_ERROR(scc_parser_got_current_pos(parser),
                  "Multiple basic type specifiers");
        return false;
    }

    // long 不能与 void/char/float/bool 组合（但可以和 double 组合为 long
    // double）
    if (info->is_long && info->is_float) {
        SCC_ERROR(scc_parser_got_current_pos(parser),
                  "'long' and 'float' cannot be combined");
        return false;
    }
    if (info->is_long && info->is_char) {
        SCC_ERROR(scc_parser_got_current_pos(parser),
                  "'long' and 'char' cannot be combined");
        return false;
    }
    if (info->is_long && info->is_bool) {
        SCC_ERROR(scc_parser_got_current_pos(parser),
                  "'long' and 'bool' cannot be combined");
        return false;
    }
    // long 与 double 可以组合为 long double
    if (info->is_long_long && info->is_double) {
        SCC_ERROR(scc_parser_got_current_pos(parser),
                  "'long long' and 'double' cannot be combined");
        return false;
    }
    // short 只能与 int 组合（默认 int），不能与 double/float 等
    if (info->is_short &&
        (info->is_double || info->is_float || info->is_bool || info->is_void)) {
        SCC_ERROR(scc_parser_got_current_pos(parser),
                  "'short' cannot be combined with this type");
        return false;
    }
    // _Complex 只能与 float/double/long double 组合（或单独出现？C99 中
    // _Complex 本身不是类型，必须跟浮点类型）
    if (info->is_complex && !info->is_float && !info->is_double) {
        SCC_ERROR(scc_parser_got_current_pos(parser),
                  "'complex' must be combined with a floating type");
        return false;
    }
    // 如果用户定义了类型（struct/typedef），不能与任何其他类型说明符混合
    if (info->user_type != nullptr && basic_count > 0) {
        SCC_ERROR(
            scc_parser_got_current_pos(parser),
            "Cannot combine user-defined type with basic type specifiers");
        return false;
    }
    return true;
}
static scc_ast_qual_type_t *build_type_from_info(scc_parser_t *parser,
                                                 type_spec_info_t *info,
                                                 scc_pos_t pos) {
    // 如果有用户定义类型，直接返回（注意可能需要复制或共享）
    if (info->user_type) {
        return info->user_type; // 假设 parse_struct_union_enum 已分配好节点
    }

    // 确定基础类型
    scc_ast_builtin_type_t builtin;

    if (info->is_void) {
        builtin = SCC_AST_BUILTIN_TYPE_VOID;
    } else if (info->is_bool) {
        builtin = SCC_AST_BUILTIN_TYPE_BOOL;
    } else if (info->is_float) {
        builtin = SCC_AST_BUILTIN_TYPE_FLOAT;
        if (info->is_complex)
            builtin = SCC_AST_BUILTIN_TYPE_COMPLEX_FLOAT;
    } else if (info->is_double) {
        if (info->is_long) {
            builtin = SCC_AST_BUILTIN_TYPE_LONG_DOUBLE;
        } else {
            builtin = SCC_AST_BUILTIN_TYPE_DOUBLE;
        }
        if (info->is_complex) {
            // 需要根据实际情况映射到 COMPLEX_DOUBLE 或 COMPLEX_LONG_DOUBLE
            builtin = info->is_long ? SCC_AST_BUILTIN_TYPE_COMPLEX_LONG_DOUBLE
                                    : SCC_AST_BUILTIN_TYPE_COMPLEX_DOUBLE;
        }
    } else {
        // 整数类型
        // 如果没有指定任何整数基本类型，默认为 int
        if (!info->is_char && !info->is_short && !info->is_int &&
            !info->is_long && !info->is_long_long) {
            info->is_int = true;
        }

        if (info->is_char) {
            if (info->is_unsigned)
                builtin = SCC_AST_BUILTIN_TYPE_UNSIGNED_CHAR;
            else if (!info->is_signed)
                builtin = SCC_AST_BUILTIN_TYPE_CHAR;
            else
                builtin = SCC_AST_BUILTIN_TYPE_SIGNED_CHAR;
        } else if (info->is_short) {
            builtin = info->is_unsigned ? SCC_AST_BUILTIN_TYPE_UNSIGNED_SHORT
                      : info->is_signed ? SCC_AST_BUILTIN_TYPE_SIGNED_SHORT
                                        : SCC_AST_BUILTIN_TYPE_SHORT;
        } else if (info->is_long_long) {
            builtin = info->is_unsigned
                          ? SCC_AST_BUILTIN_TYPE_UNSIGNED_LONG_LONG
                      : info->is_signed ? SCC_AST_BUILTIN_TYPE_SIGNED_LONG_LONG
                                        : SCC_AST_BUILTIN_TYPE_LONG_LONG;
        } else if (info->is_long) {
            builtin = info->is_unsigned ? SCC_AST_BUILTIN_TYPE_UNSIGNED_LONG
                      : info->is_signed ? SCC_AST_BUILTIN_TYPE_SIGNED_LONG
                                        : SCC_AST_BUILTIN_TYPE_LONG;
        } else {
            builtin = info->is_unsigned ? SCC_AST_BUILTIN_TYPE_UNSIGNED_INT
                      : info->is_signed ? SCC_AST_BUILTIN_TYPE_SIGNED_INT
                                        : SCC_AST_BUILTIN_TYPE_INT;
        }
    }

    scc_ast_module_get_builtin_type(parser->ast_module, builtin);
    scc_ast_qual_type_t *type = SCC_AST_ALLOC_QUAL_TYPE(parser->ast_module);
    scc_ast_type_builtin_init(type, parser->ast_module, builtin, pos);
    return type;
}

static scc_ast_qual_type_t *parse_record_type(scc_parser_t *parser,
                                              scc_pos_t *pos,
                                              scc_ast_node_kind_t type_kind) {
    scc_lexer_tok_t tok;
    // skip 'struct' or 'union' or 'enum'
    scc_parser_next_consume(parser, &tok);
    *pos = tok.loc;
    scc_lexer_tok_drop(&tok);

    const scc_lexer_tok_t *tok_ptr = scc_parser_peek(parser);
    if (tok_ptr == nullptr) {
        SCC_ERROR(scc_parser_got_current_pos(parser), "Unexpected EOF");
        return nullptr;
    }
    const char *name = nullptr;

    if (tok_ptr->type == SCC_TOK_IDENT) {
        scc_parser_next_consume(parser, &tok);
        tok_ptr = scc_parser_peek(parser);
        name = scc_ast_module_intern(parser->ast_module,
                                     scc_str_as_cstr(&tok.lexeme));
    } else if (tok_ptr->type != SCC_TOK_L_BRACE) {
        SCC_ERROR(scc_parser_got_current_pos(parser),
                  "Expected name in struct/union/enum specifier");
        return nullptr;
    }

    scc_str_t symbol_name;
    switch (type_kind) {
    case SCC_AST_TYPE_ENUM:
        symbol_name = scc_str_from_cstr("$E_");
        break;
    case SCC_AST_TYPE_STRUCT:
        symbol_name = scc_str_from_cstr("$S_");
        break;
    case SCC_AST_TYPE_UNION:
        symbol_name = scc_str_from_cstr("$U_");
        break;
    default:
        UNREACHABLE();
        break;
    }
    scc_ast_qual_type_t *type = nullptr;
    if (name == nullptr) {
        name = "<anonymous>";
    }
    scc_str_append_cstr(&symbol_name, name, scc_strlen(name));

    type = scc_parse_got_type(parser, scc_str_as_cstr(&symbol_name));
    if (type == nullptr) {
        scc_ast_canon_type_t *canon =
            scc_ast_module_alloc_type(parser->ast_module);
        scc_ast_decl_t *decl = SCC_AST_ALLOC_DECL(parser->ast_module);

        scc_ast_node_kind_t decl_kind;
        switch (type_kind) {
        case SCC_AST_TYPE_ENUM:
            decl_kind = SCC_AST_DECL_ENUM;
            break;
        case SCC_AST_TYPE_STRUCT:
            decl_kind = SCC_AST_DECL_STRUCT;
            break;
        case SCC_AST_TYPE_UNION:
            decl_kind = SCC_AST_DECL_UNION;
            break;
        default:
            UNREACHABLE();
            break;
        }
        _scc_ast_decl_record_init(decl, decl_kind, name, nullptr, *pos);

        // FIXME 必须立即挂载到AST但是需要hack
        {
            scc_vec_push(parser->translation_unit->declarations, decl);
        }

        scc_ast_qual_type_t *qual_type =
            SCC_AST_ALLOC_QUAL_TYPE(parser->ast_module);
        _scc_ast_type_record_init(qual_type, canon, type_kind, name, decl,
                                  *pos);
        scc_parse_type_sema(parser, qual_type);
        type = scc_parse_got_type(parser, scc_str_as_cstr(&symbol_name));
        Assert(type == qual_type);
    }
    Assert(type != nullptr);
    return type;
}

static scc_ast_qual_type_t *
parse_struct_union_type(scc_parser_t *parser, scc_ast_node_kind_t type_kind) {
    LOG_DEBUG("parse_struct_union_type(kind=%s)",
              type_kind == SCC_AST_TYPE_STRUCT ? "struct" : "union");
    /*
    (6.7.2.1)
        struct-or-union-specifier:
            struct-or-union identifier(opt) { struct-declaration-list }
            struct-or-union identifier
    (6.7.2.1)
        struct-or-union:
            struct
            union
    (6.7.2.1)
        struct-declaration-list:
            struct-declaration
            struct-declaration-list struct-declaration
    (6.7.2.1)
        struct-declaration:
            specifier-qualifier-list struct-declarator-list ;
    (6.7.2.1)
        specifier-qualifier-list:
            type-specifier specifier-qualifier-list(opt)
            type-qualifier specifier-qualifier-list(opt)
    (6.7.2.1)
        struct-declarator-list:
            struct-declarator
            struct-declarator-list , struct-declarator
    (6.7.2.1)
        struct-declarator:
            declarator
            declarator(opt) : constant-expression
    */
    // FIXME check struct/union
    scc_lexer_tok_t tok = {0};
    scc_pos_t pos = scc_pos_create();

    scc_ast_qual_type_t *type = parse_record_type(parser, &pos, type_kind);
    Assert(type != nullptr);
    scc_ast_decl_t *decl = type->type->record.decl;
    Assert(decl != nullptr);

    const scc_lexer_tok_t *tok_ptr = scc_parser_peek(parser);
    if (tok_ptr && tok_ptr->type == SCC_TOK_L_BRACE) {
        scc_parser_next_consume(parser, nullptr);
        while (1) {
            tok_ptr = scc_parser_peek(parser);
            if (tok_ptr == nullptr) {
                SCC_ERROR(scc_parser_got_current_pos(parser),
                          "Unexpected EOF in enum specifier");
                break;
            }

            scc_ast_qual_type_t *new_type =
                scc_parse_declaration_specifiers(parser);
            if (new_type != nullptr) {
                scc_ast_decl_t *new_decl =
                    scc_parse_declarator(parser, new_type);
                if (new_decl != nullptr) {
                    scc_vec_push(decl->record.fields, new_decl);
                    continue;
                }
            }

            if (tok_ptr->type == SCC_TOK_SEMICOLON) {
                // FIXME check semicolon
                scc_parser_next_consume(parser, nullptr);
            } else if (tok_ptr->type == SCC_TOK_R_BRACE) {
                scc_parser_next_consume(parser, nullptr);
                break;
            } else {
                SCC_ERROR(scc_parser_got_current_pos(parser),
                          "Unexpected token in struct/union specifier");
                scc_parser_next_consume(parser, nullptr);
                break;
            }
        }
    }

    return type;
}

static scc_ast_qual_type_t *parse_enum_type(scc_parser_t *parser) {
    LOG_DEBUG("parse_enum_type()");
    /*
    (6.7.2.2)
        enum-specifier:
            enum identifier(opt) { enumerator-list }
            enum identifier(opt) { enumerator-list , }
            enum identifier
    (6.7.2.2)
        enumerator-list:
            enumerator
            enumerator-list , enumerator
    (6.7.2.2)
        enumerator:
            enumeration-constant
            enumeration-constant = constant-expression
    */
    scc_lexer_tok_t tok;
    scc_pos_t pos = scc_pos_create();

    scc_ast_qual_type_t *type =
        parse_record_type(parser, &pos, SCC_AST_TYPE_ENUM);
    Assert(type != nullptr);
    scc_ast_decl_t *decl = type->type->record.decl;
    Assert(decl != nullptr);

    const scc_lexer_tok_t *tok_ptr = scc_parser_peek(parser);
    if (tok_ptr && tok_ptr->type == SCC_TOK_L_BRACE) {
        scc_parser_next_consume(parser, nullptr);
        while (1) {
            tok_ptr = scc_parser_peek(parser);
            if (tok_ptr == nullptr) {
                SCC_ERROR(scc_parser_got_current_pos(parser),
                          "Unexpected EOF in enum specifier");
                break;
            }

            scc_parser_next_consume(parser, &tok);
            if (tok.type != SCC_TOK_IDENT) {
                SCC_ERROR(scc_parser_got_current_pos(parser),
                          "Expected identifier in enum specifier");
                break;
            }

            scc_ast_expr_t *enum_item_init = nullptr;
            if (scc_parser_consume_if(parser, SCC_TOK_ASSIGN)) {
                enum_item_init = scc_parser_constant_expression(parser);
            }

            scc_ast_decl_t *enum_item_decl =
                SCC_AST_ALLOC_DECL(parser->ast_module);
            Assert(enum_item_decl != nullptr);
            scc_ast_decl_val_init(
                enum_item_decl, type,
                scc_ast_module_intern(parser->ast_module,
                                      scc_str_as_cstr(&tok.lexeme)),
                enum_item_init, tok.loc);
            scc_vec_push(decl->record.fields, enum_item_decl);

            tok_ptr = scc_parser_peek(parser);

            cbool got_comma = false;
            if (tok_ptr && tok_ptr->type == SCC_TOK_COMMA) {
                scc_parser_next_consume(parser, nullptr);
                tok_ptr = scc_parser_peek(parser);
                got_comma = true;
            }
            if (tok_ptr && tok_ptr->type == SCC_TOK_R_BRACE) {
                scc_parser_next_consume(parser, nullptr);
                break;
            } else {
                if (got_comma) {
                    continue;
                }
                SCC_ERROR(tok_ptr != nullptr
                              ? tok_ptr->loc
                              : scc_parser_got_current_pos(parser),
                          "Unexpected token in enum specifier");
                scc_parser_next_consume(parser, nullptr);
                break;
            }
        }
    }

    scc_vec_foreach(decl->record.fields, i) {
        scc_ast_decl_t *enum_decl = scc_vec_at(decl->record.fields, i);
        scc_parse_decl_sema(parser, enum_decl);
    }

    return type;
}

static scc_ast_qual_type_t *parse_type_specifier(scc_parser_t *parser) {
    LOG_TRACE("parse_type_specifier()");
    type_spec_info_t info = {0};
    if (!scc_parse_is_type_specifier_start(parser))
        return nullptr;
    const scc_lexer_tok_t *tok_ptr = nullptr;
    tok_ptr = scc_parser_peek(parser);
    if (tok_ptr == nullptr) {
        return nullptr;
    }
    scc_pos_t pos = tok_ptr->loc;

    switch (tok_ptr->type) {
    case SCC_TOK_STRUCT:
    case SCC_TOK_UNION:
        info.user_type = parse_struct_union_type(
            parser, tok_ptr->type == SCC_TOK_STRUCT ? SCC_AST_TYPE_STRUCT
                                                    : SCC_AST_TYPE_UNION);
        goto done;
    case SCC_TOK_ENUM:
        info.user_type = parse_enum_type(parser);
        goto done;
    case SCC_TOK_IDENT:
        info.user_type =
            scc_parse_got_type(parser, scc_str_as_cstr(&tok_ptr->lexeme));
        if (info.user_type == nullptr) {
            SCC_ERROR(scc_parser_got_current_pos(parser),
                      "Expected type specifier %s",
                      scc_str_as_cstr(&tok_ptr->lexeme));
        }
        scc_parser_next_consume(parser, nullptr);
        Assert(info.user_type != nullptr);
        goto done;
    default:
        break;
    }

    while (1) {
        tok_ptr = scc_parser_peek(parser);
        if (tok_ptr == nullptr) {
            break;
        }
        switch (tok_ptr->type) {
        case SCC_TOK_VOID:
            if (info.is_void)
                goto duplicate_error;
            info.is_void = true;
            scc_parser_next_consume(parser, nullptr);
            break;
        case SCC_TOK_CHAR:
            if (info.is_char)
                goto duplicate_error;
            info.is_char = true;
            scc_parser_next_consume(parser, nullptr);
            break;
        case SCC_TOK_SHORT:
            if (info.is_short)
                goto duplicate_error;
            info.is_short = true;
            scc_parser_next_consume(parser, nullptr);
            break;
        case SCC_TOK_INT:
            if (info.is_int)
                goto duplicate_error;
            info.is_int = true;
            scc_parser_next_consume(parser, nullptr);
            break;
        case SCC_TOK_LONG:
            // long 可以出现两次
            if (info.is_long_long) {
                SCC_ERROR(scc_parser_got_current_pos(parser),
                          "Three 'long's in type specifier");
                return nullptr;
            }
            if (info.is_long) {
                info.is_long_long = true;
                info.is_long = false; // 升级为 long long
            } else {
                info.is_long = true;
            }
            scc_parser_next_consume(parser, nullptr);
            break;
        case SCC_TOK_FLOAT:
            if (info.is_float)
                goto duplicate_error;
            info.is_float = true;
            scc_parser_next_consume(parser, nullptr);
            break;
        case SCC_TOK_DOUBLE:
            if (info.is_double)
                goto duplicate_error;
            info.is_double = true;
            scc_parser_next_consume(parser, nullptr);
            break;
        case SCC_TOK_BOOL:
            if (info.is_bool)
                goto duplicate_error;
            info.is_bool = true;
            scc_parser_next_consume(parser, nullptr);
            break;
        case SCC_TOK_SIGNED:
            if (info.is_unsigned || info.is_signed) {
                SCC_ERROR(scc_parser_got_current_pos(parser),
                          "Both 'signed' and 'unsigned' in type specifier");
                return nullptr;
            }
            info.is_signed = true;
            scc_parser_next_consume(parser, nullptr);
            break;
        case SCC_TOK_UNSIGNED:
            if (info.is_unsigned || info.is_signed) {
                SCC_ERROR(scc_parser_got_current_pos(parser),
                          "Both 'signed' and 'unsigned' in type specifier");
                return nullptr;
            }
            info.is_unsigned = true;
            scc_parser_next_consume(parser, nullptr);
            break;
        case SCC_TOK_COMPLEX:
            if (info.is_complex)
                goto duplicate_error;
            info.is_complex = true;
            scc_parser_next_consume(parser, nullptr);
            break;
        default:
            goto done;
        }
    }
done:
    if (!check_type_combinations(parser, &info)) {
        return nullptr;
    }
    return build_type_from_info(parser, &info, pos);
duplicate_error:
    SCC_ERROR(scc_parser_got_current_pos(parser), "Duplicate type specifier");
    return nullptr;
}

static scc_ast_qual_type_t *
parse_pointer(scc_parser_t *parser, scc_ast_qual_type_t *pointee,
              scc_ast_qual_type_t **delay_pointee_ptr) {
    LOG_TRACE("parse_pointer()");
    /*
    pointer:
        * type-qualifier-list(opt)
        * type-qualifier-list(opt) pointer
    */
    const scc_lexer_tok_t *tok_ptr = scc_parser_peek(parser);
    if (tok_ptr == nullptr || tok_ptr->type != SCC_TOK_MUL) {
        return pointee;
    }
    scc_pos_t pos = tok_ptr->loc;
    scc_parser_next_consume(parser, nullptr);

    scc_ast_qual_type_t *pointer = SCC_AST_ALLOC_QUAL_TYPE(parser->ast_module);
    if (pointee == nullptr) {
        Assert(delay_pointee_ptr != nullptr);
        *delay_pointee_ptr = pointer;
        pointee = pointer;
    }

    scc_ast_canon_type_t *canon = scc_ast_module_alloc_type(parser->ast_module);
    scc_ast_type_pointer_init(pointer, canon, pointee, pos);
    pointer->quals = parse_type_qualifier_list(parser, pointer->quals);

    return parse_pointer(parser, pointer, delay_pointee_ptr);
}

static void parse_parameter_type_list(scc_parser_t *parser,
                                      scc_ast_decl_vec_t *params) {
    LOG_TRACE("parse_parameter_type_list()");
    /*
    (6.7.5) parameter-type-list:
        parameter-list
        parameter-list , ...
    (6.7.5) parameter-list:
        parameter-declaration
        parameter-list , parameter-declaration
    (6.7.5) parameter-declaration:
        declaration-specifiers declarator
        declaration-specifiers abstract-declarator(opt)
    */
    scc_ast_decl_t *param = nullptr;
    scc_ast_decl_t *decl = nullptr;
    const scc_lexer_tok_t *tok_ptr = nullptr;
    while (1) {
        // FIXME
        scc_ast_qual_type_t *type = scc_parse_declaration_specifiers(parser);
        if (type == nullptr) {
            break;
        }
        decl = scc_parse_declarator(parser, type);
        if (decl == nullptr) {
            break;
        }

        // TODO Check validation
        param = SCC_AST_ALLOC_DECL(parser->ast_module);
        Assert(param != nullptr);
        scc_ast_decl_param_init(param, decl->var.type, decl->name,
                                scc_vec_size(*params), decl->base.loc);
        // FIXME free all node
        scc_free(decl);

        scc_vec_push(*params, param);

        tok_ptr = scc_parser_peek(parser);
        if (tok_ptr->type != SCC_TOK_COMMA) {
            break;
        }

        scc_parser_next_consume(parser, nullptr);
        tok_ptr = scc_parser_peek(parser);
        if (tok_ptr->type == SCC_TOK_ELLIPSIS) {
            param = SCC_AST_ALLOC_DECL(parser->ast_module);
            Assert(param != nullptr);
            // FIXME
            type = SCC_AST_ALLOC_QUAL_TYPE(parser->ast_module);
            scc_ast_type_builtin_init(type, parser->ast_module,
                                      SCC_AST_BUILTIN_TYPE_VA_LIST,
                                      tok_ptr->loc);
            scc_ast_decl_param_init(param, type, nullptr, scc_vec_size(*params),
                                    tok_ptr->loc);
            scc_parser_next_consume(parser, nullptr);
            scc_vec_push(*params, param);
            break;
        }
    }
}

static inline cbool parse_function_parameters_start(scc_parser_t *parser) {
    const scc_lexer_tok_t *tok_ptr = scc_parser_peek(parser);
    if (tok_ptr == nullptr) {
        return false;
    }
    if (scc_parse_is_decl_specifier_start(parser)) {
        return true;
    }
    if (tok_ptr->type == SCC_TOK_R_PAREN) {
        return true;
    }
    return false;
}

static void parse_function_parameters(scc_parser_t *parser,
                                      scc_ast_decl_vec_t *params) {
    // FIXME ?
    // if (!scc_parser_consume_if(parser, SCC_TOK_L_PAREN)) {
    //     SCC_ERROR(scc_parser_got_current_pos(parser),"Expect '('");
    // }
    scc_vec_init(*params);
    parse_parameter_type_list(parser, params);
    if (!scc_parser_consume_if(parser, SCC_TOK_R_PAREN)) {
        SCC_ERROR(scc_parser_got_current_pos(parser), "expect ')'");
    }
}

static scc_ast_expr_t *parse_array_size_type(scc_parser_t *parser) {
    const scc_lexer_tok_t *tok_ptr = nullptr;
    if (!scc_parser_consume_if(parser, SCC_TOK_L_BRACKET)) {
        SCC_ERROR(scc_parser_got_current_pos(parser), "Expect '['");
        parser->errcode = 1;
        return nullptr;
    }

    scc_ast_expr_t *size = nullptr;
    scc_ast_decl_specifier_t quals = {0};
    if (scc_parse_is_type_qualifier_start(parser)) {
        // static assignment-expression
        // assignment-expression(opt)
        if (scc_parser_consume_if(parser, SCC_TOK_STATIC)) {
            // TODO
        }
        tok_ptr = scc_parser_peek(parser);
        if (tok_ptr != nullptr && tok_ptr->type != SCC_TOK_R_BRACKET) {
            size = scc_parse_expression(parser);
        }
    } else if (scc_parser_consume_if(parser, SCC_TOK_MUL)) {
        // [ * ]
    } else if (scc_parser_consume_if(parser, SCC_TOK_STATIC)) {
        // type-qualifier-list(opt) assignment-expression
        parse_type_qualifier_list(parser, quals);
        size = scc_parse_expression(parser);
    } else {
        // assignment-expression(opt)
        tok_ptr = scc_parser_peek(parser);
        if (tok_ptr != nullptr && tok_ptr->type != SCC_TOK_R_BRACKET) {
            size = scc_parse_expression(parser);
        }
    }
    if (!scc_parser_consume_if(parser, SCC_TOK_R_BRACKET)) {
        SCC_ERROR(scc_parser_got_current_pos(parser), "expect ']'");
        parser->errcode = 1;
        return nullptr;
    }
    return size;
}

static scc_ast_qual_type_t *
parse_declarator(scc_parser_t *parser, scc_ast_qual_type_t *base,
                 scc_ast_qual_type_t **delay_pointee_ptr,
                 scc_lexer_tok_t *tok_ident) {
    /*
    (6.7.5) declarator:
        pointer(opt) direct-declarator
    (6.7.5) direct-declarator:
        identifier
        ( declarator )
        direct-declarator [ type-qualifier-list(opt)
            assignment-expression(opt) ]
        direct-declarator [ static type-qualifier-list(opt)
            assignment-expression ]
        direct-declarator [ type-qualifier-list static
            assignment-expression ]
        direct-declarator [ type-qualifier-list(opt) * ]
        direct-declarator ( parameter-type-list )
        direct-declarator ( identifier-list(opt) )
    */
    scc_ast_qual_type_t *ret = parse_pointer(parser, base, delay_pointee_ptr);
    return parse_direct_declarator(parser, ret, delay_pointee_ptr, tok_ident);
}

static scc_ast_qual_type_t *
parse_direct_declarator(scc_parser_t *parser, scc_ast_qual_type_t *base,
                        scc_ast_qual_type_t **delay_pointee_ptr,
                        scc_lexer_tok_t *tok_ident) {
    LOG_TRACE("parse_direct_declarator()");
    const scc_lexer_tok_t *tok_ptr = nullptr;
    scc_ast_qual_type_t *ret = nullptr;
    scc_ast_canon_type_t *canon = scc_ast_module_alloc_type(parser->ast_module);
    // direct-abstract-declarator
    tok_ptr = scc_parser_peek(parser);
    if (tok_ptr == nullptr) {
        return base;
    }

    if (tok_ptr->type == SCC_TOK_IDENT) {
        Assert(tok_ident != nullptr);
        if (tok_ident->type != SCC_TOK_UNKNOWN) {
            SCC_ERROR(scc_parser_got_current_pos(parser),
                      "Got double identifier in declarator");
            return base;
        }
        scc_parser_next_consume(parser, tok_ident);

        return parse_direct_declarator(parser, base, delay_pointee_ptr,
                                       tok_ident);
    } else if (tok_ptr->type == SCC_TOK_L_PAREN) {
        // () SCC_TOK_L_PAREN
        scc_parser_next_consume(parser, nullptr);
        scc_ast_qual_type_t *delay_pointee = nullptr;
        if (parse_function_parameters_start(parser)) {
            scc_ast_decl_vec_t params;
            parse_function_parameters(parser, &params);
            ret = SCC_AST_ALLOC_QUAL_TYPE(parser->ast_module);
            // FIXME
            scc_ast_type_function_init(ret, canon, base, &params,
                                       base->base.loc);
            return parse_direct_declarator(parser, ret, delay_pointee_ptr,
                                           tok_ident);
        } else {
            ret = parse_declarator(parser, nullptr, &delay_pointee, tok_ident);
            if (ret == nullptr) {
                SCC_ERROR(tok_ident->loc, "parse_declarator failed");
                Panic("parse_declarator failed ret == nullptr");
            }
            if (!scc_parser_consume_if(parser, SCC_TOK_R_PAREN)) {
                SCC_ERROR(scc_parser_got_current_pos(parser), "expect ')'");
            }
            base = parse_direct_declarator(parser, base, delay_pointee_ptr,
                                           tok_ident);
            Assert(SCC_AST_IS_A(scc_ast_qual_type_t, base));
            Assert(delay_pointee != nullptr);
            scc_ast_mut_canon_type(delay_pointee)->pointer.pointee = base;
            return ret;
        }
    } else if (tok_ptr->type == SCC_TOK_L_BRACKET) {
        // [] SCC_TOK_L_BRACKET
        scc_ast_expr_t *size = parse_array_size_type(parser);
        scc_ast_qual_type_t *ret = SCC_AST_ALLOC_QUAL_TYPE(parser->ast_module);
        base =
            parse_direct_declarator(parser, base, delay_pointee_ptr, tok_ident);
        // FIXME
        scc_ast_type_array_init(ret, canon, base, size, base->base.loc);
        return ret;
    } else {
        return base;
    }
}

static scc_ast_qual_type_t *
parse_abstract_declarator(scc_parser_t *parser, scc_ast_qual_type_t *base,
                          scc_ast_qual_type_t **delay_pointee_ptr) {
    /*
    (6.7.6) abstract-declarator:
        pointer
        pointer(opt) direct-abstract-declarator
    (6.7.6) direct-abstract-declarator:
        ( abstract-declarator )
        direct-abstract-declarator(opt) [ type-qualifier-list (opt)
            assignment-expression(opt) ]
        direct-abstract-declarator(opt) [ static type-qualifier-list(opt)
            assignment-expression ]
        direct-abstract-declarator(opt) [ type-qualifier-list static
            assignment-expression ]
        direct-abstract-declarator(opt) [ * ]
        direct-abstract-declarator(opt) ( parameter-type-list(opt) )
    */
    scc_ast_qual_type_t *ret = parse_pointer(parser, base, delay_pointee_ptr);
    ret = parse_direct_abstract_declarator(parser, ret, delay_pointee_ptr);
    return ret;
}

static scc_ast_qual_type_t *
parse_direct_abstract_declarator(scc_parser_t *parser,
                                 scc_ast_qual_type_t *base,
                                 scc_ast_qual_type_t **delay_pointee_ptr) {
    LOG_TRACE("parse_direct_abstract_declarator()");
    const scc_lexer_tok_t *tok_ptr = nullptr;
    scc_ast_qual_type_t *ret = nullptr;
    scc_ast_canon_type_t *canon = scc_ast_module_alloc_type(parser->ast_module);
    // direct-abstract-declarator
    tok_ptr = scc_parser_peek(parser);
    if (tok_ptr == nullptr) {
        return base;
    }

    if (tok_ptr->type == SCC_TOK_L_PAREN) {
        // () SCC_TOK_L_PAREN
        scc_parser_next_consume(parser, nullptr);
        scc_ast_qual_type_t *delay_pointee = nullptr;
        if (parse_function_parameters_start(parser)) {
            scc_ast_decl_vec_t params;
            parse_function_parameters(parser, &params);
            ret = SCC_AST_ALLOC_QUAL_TYPE(parser->ast_module);
            // FIXME
            scc_ast_type_function_init(ret, canon, base, &params,
                                       base->base.loc);
            return parse_direct_abstract_declarator(parser, ret,
                                                    delay_pointee_ptr);
        } else {
            ret = parse_abstract_declarator(parser, nullptr, &delay_pointee);
            Assert(ret != nullptr);
            if (!scc_parser_consume_if(parser, SCC_TOK_R_PAREN)) {
                SCC_ERROR(scc_parser_got_current_pos(parser), "expect ')'");
            }
            base = parse_direct_abstract_declarator(parser, base,
                                                    delay_pointee_ptr);
            Assert(delay_pointee != nullptr);
            scc_ast_mut_canon_type(delay_pointee)->pointer.pointee = base;
        }
        return ret;
    } else if (tok_ptr->type == SCC_TOK_L_BRACKET) {
        // [] SCC_TOK_L_BRACKET
        scc_ast_expr_t *size = parse_array_size_type(parser);
        scc_ast_qual_type_t *ret = SCC_AST_ALLOC_QUAL_TYPE(parser->ast_module);
        base =
            parse_direct_abstract_declarator(parser, base, delay_pointee_ptr);
        // FIXME
        scc_ast_type_array_init(ret, canon, base, size, base->base.loc);
        return ret;
    } else {
        return base;
    }
}

scc_ast_decl_t *scc_parse_declarator(scc_parser_t *parser,
                                     scc_ast_qual_type_t *type) {
    LOG_DEBUG("scc_parse_declarator()");
    scc_lexer_tok_t decl_name_tok = {0};
    scc_ast_qual_type_t *decl_type =
        parse_declarator(parser, type, nullptr, &decl_name_tok);
    scc_ast_decl_t *decl = nullptr;
    decl = SCC_AST_ALLOC_DECL(parser->ast_module);
    Assert(decl != nullptr);
    Assert(decl_name_tok.type == SCC_TOK_IDENT ||
           decl_name_tok.type == SCC_TOK_UNKNOWN);

    // FIXME memory leak
    const char *name =
        decl_name_tok.type == SCC_TOK_IDENT
            ? scc_ast_module_intern(parser->ast_module,
                                    scc_str_as_cstr(&decl_name_tok.lexeme))
            : nullptr;

    if (decl_type->base.type == SCC_AST_TYPE_FUNCTION) {
        scc_ast_decl_func_init(decl, decl_type, name, nullptr,
                               decl_name_tok.loc);
        // TODO using sema to change it
        if (type->quals.is_inline) {
            decl_type->quals.is_inline = true;
        } else {
            type->quals.is_inline = false;
        }
    } else {
        scc_ast_decl_unsafe_val_init(decl, decl_type, name, nullptr,
                                     decl_name_tok.loc);
    }

    // if (decl_name_tok.type != SCC_TOK_IDENT) {
    //     if (decl_type->base.type == SCC_AST_TYPE_STRUCT ||
    //         decl_type->base.type == SCC_AST_TYPE_UNION ||
    //         decl_type->base.type == SCC_AST_TYPE_ENUM) {
    //         if (scc_ast_canon_type(decl_type)->record.decl == nullptr) {
    //             Panic("Expected a struct/union/enum declaration name");
    //         }
    //         decl = scc_ast_canon_type(decl_type)->record.decl;
    //     } else {
    //         // TODO();
    //         // decl = SCC_AST_ALLOC_DECL(parser->ast_module);
    //         // scc_ast_decl_unsafe_val_init(decl, type, nullptr, nullptr,
    //         //                              decl_type->base.loc);
    //     }
    // }
    return decl;
}

scc_ast_qual_type_t *scc_parse_declaration_specifiers(scc_parser_t *parser) {
    LOG_DEBUG("scc_parse_declaration_specifiers()");
    if (!scc_parse_is_decl_specifier_start(parser)) {
        return nullptr;
    }
    scc_ast_decl_specifier_t spec = {0};

    if (scc_parser_consume_if(parser, SCC_TOK_TYPEDEF)) {
        spec.is_typedef = true;
    }

    spec = parse_declaration_specifiers_list(parser, spec);
    scc_ast_qual_type_t *specifier = parse_type_specifier(parser);
    if (specifier == nullptr) {
        SCC_ERROR(scc_parser_got_current_pos(parser),
                  "declaration specifier can't have type specifier");
        return nullptr;
    }
    specifier->quals = spec;

    return specifier;
}

scc_ast_qual_type_t *scc_parse_type_name(scc_parser_t *parser) {
    LOG_DEBUG("scc_parse_type_name()");
    if (!(scc_parse_is_type_specifier_start(parser) ||
          scc_parse_is_type_qualifier_start(parser))) {
        return nullptr;
    }

    scc_ast_qual_type_t *ret = nullptr;
    scc_ast_decl_specifier_t spec = {0};
    spec = parse_type_qualifier_list(parser, spec);
    ret = parse_type_specifier(parser);
    if (ret != nullptr) {
        ret->quals = spec;
    }
    ret = parse_abstract_declarator(parser, ret, nullptr);
    return ret;
}
