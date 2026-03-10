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
        struct-or-union identifieropt { struct-declaration-list }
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
        enum identifieropt { enumerator-list }
        enum identifieropt { enumerator-list ,}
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
(6.7.5)
    pointer:
        * type-qualifier-list(opt)
        * type-qualifier-list(opt) pointer
(6.7.5)
    type-qualifier-list:
        type-qualifier
        type-qualifier-list type-qualifier
(6.7.5)
    parameter-type-list:
        parameter-list
        parameter-list , ...
(6.7.5)
    parameter-list:
        parameter-declaration
        parameter-list , parameter-declaration
(6.7.5)
    parameter-declaration:
        declaration-specifiers declarator
        declaration-specifiers abstract-declaratoropt
(6.7.5)
    identifier-list:
        identifier
        identifier-list , identifier
*/

#include <parser_utils.h>
#include <scc_parser.h>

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
    const scc_lexer_tok_t *tok = scc_parser_peek(parser);

    switch (tok->type) {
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

    // typedef 名称（标识符也可能是类型说明符）
    case SCC_TOK_IDENT:
        // 需要检查标识符是否在符号表中定义为 typedef
        // 这里简化处理：假设所有标识符都可能是 typedef
        // 在实际解析器中，需要查询符号表
        // TODO
        return false;

    default:
        return false;
    }
}

cbool scc_parse_is_type_specifier_start(scc_parser_t *parser) {
    const scc_lexer_tok_t *tok = scc_parser_peek(parser);

    switch (tok->type) {
    // 基本类型说明符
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
    // 复合类型说明符
    case SCC_TOK_STRUCT:
    case SCC_TOK_UNION:
    case SCC_TOK_ENUM:
        return true;

    // typedef 名称
    case SCC_TOK_IDENT:
        // 需要检查标识符是否在符号表中定义为 typedef
        return true;

    default:
        return false;
    }
}

cbool scc_parse_is_type_qualifier_start(scc_parser_t *parser) {
    const scc_lexer_tok_t *tok = scc_parser_peek(parser);

    switch (tok->type) {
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
    const scc_lexer_tok_t *tok = scc_parser_peek(parser);

    switch (tok->type) {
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

scc_ast_type_t *scc_parse_type(scc_parser_t *parser) {
    if (!scc_parse_is_decl_specifier_start(parser)) {
        return null;
    }
    const scc_lexer_tok_t *tok_ptr = scc_parser_peek(parser);
    scc_ast_type_t *ret = null;
    if (tok_ptr->type == SCC_TOK_INT) {
        scc_lexer_tok_t tok;
        scc_parser_next_consume(parser, &tok);
        ret = scc_malloc(sizeof(scc_ast_type_t));
        if (ret == null) {
            LOG_FATAL("memory alloc failed");
            return ret;
        }
        ret->base.type = SCC_AST_TYPE_BUILTIN;
        ret->base.loc = tok_ptr->loc;
        ret->builtin.type = SCC_AST_BUILTIN_TYPE_INT;
        scc_lexer_tok_drop(&tok);
    }
    return ret;
}

// // 前向声明辅助函数
// static scc_ast_type_t *parse_specifier_qualifier_list(scc_parser_t *parser,
//                                                       usize *offset);
// static scc_ast_type_t *parse_abstract_declarator(scc_parser_t *parser,
//                                                  usize *offset,
//                                                  scc_ast_type_t *base_type);
// static scc_ast_type_t *
// parse_direct_abstract_declarator(scc_parser_t *parser, usize *offset,
//                                  scc_ast_type_t *base_type);
// static scc_ast_type_t *parse_pointer(scc_parser_t *parser, usize *offset);
// static scc_ast_decl_specifier_t parse_type_qualifier_list(scc_parser_t
// *parser,
//                                                           usize *offset);
// static scc_ast_type_t *parse_struct_or_union_specifier(scc_parser_t *parser,
//                                                        usize *offset);
// static scc_ast_type_t *parse_enum_specifier(scc_parser_t *parser,
//                                             usize *offset);

// // 创建内置类型节点的辅助函数
// static scc_ast_type_t *create_builtin_type(scc_ast_builtin_type_t builtin,
//                                            scc_ast_decl_specifier_t quals) {
//     scc_ast_type_t *type = (scc_ast_type_t
//     *)scc_malloc(sizeof(scc_ast_type_t)); if (!type)
//         return null;

//     type->base.type = SCC_AST_TYPE_BUILTIN;
//     type->builtin.type = builtin;
//     type->builtin.quals = quals;
//     return type;
// }

// // 创建指针类型节点的辅助函数
// static scc_ast_type_t *create_pointer_type(scc_ast_type_t *pointee,
//                                            scc_ast_decl_specifier_t quals) {
//     scc_ast_type_t *type = (scc_ast_type_t
//     *)scc_malloc(sizeof(scc_ast_type_t)); if (!type)
//         return null;

//     type->base.type = SCC_AST_TYPE_POINTER;
//     type->pointer.pointee = pointee;
//     type->pointer.quals = quals;
//     return type;
// }

// // 创建数组类型节点的辅助函数
// static scc_ast_type_t *create_array_type(scc_ast_type_t *element,
//                                          scc_ast_expr_t *size) {
//     scc_ast_type_t *type = (scc_ast_type_t
//     *)scc_malloc(sizeof(scc_ast_type_t)); if (!type)
//         return null;

//     type->base.type = SCC_AST_TYPE_ARRAY;
//     type->array.element = element;
//     type->array.size = size;
//     return type;
// }

// // 创建函数类型节点的辅助函数
// static scc_ast_type_t *create_function_type(scc_ast_type_t *return_type,
//                                             scc_ast_type_vec_t param_types,
//                                             cbool is_variadic) {
//     scc_ast_type_t *type = (scc_ast_type_t
//     *)scc_malloc(sizeof(scc_ast_type_t)); if (!type)
//         return null;

//     type->base.type = SCC_AST_TYPE_FUNCTION;
//     type->function.return_type = return_type;
//     type->function.param_types = param_types;
//     type->function.is_variadic = is_variadic;
//     return type;
// }

// /**
//  * @brief 解析类型名
//  */
// scc_ast_type_t *scc_parse_type_name(scc_parser_t *parser, usize *offset) {
//     usize start_offset = *offset;

//     // 解析 specifier-qualifier-list
//     scc_ast_type_t *type = parse_specifier_qualifier_list(parser, offset);
//     if (type == null) {
//         // TODO
//         // LOG_ERROR("Failed to parse specifier-qualifier-list at offset
//         %zu",
//         //           start_offset);
//         return null;
//     }

//     // 解析可选的 abstract-declarator
//     scc_ast_type_t *full_type = parse_abstract_declarator(parser, offset,
//     type); if (full_type == null) {
//         return type;
//     }

//     return full_type;
// }

// scc_ast_type_t *scc_parse_type(scc_parser_t *parser) {
//     usize offset = 0;
//     scc_ast_type_t *ret = scc_parse_type_name(parser, &offset);
//     if (ret == null) {
//         return null;
//     }
//     scc_lexer_stream_advance(parser->lex_stream, offset);
//     return ret;
// }

// /**
//  * @brief 检查是否为类型限定符 token
//  */
// static cbool is_type_qualifier_token(const scc_lexer_tok_t *tok) {
//     return tok->type == SCC_TOK_CONST || tok->type == SCC_TOK_RESTRICT ||
//            tok->type == SCC_TOK_VOLATILE || tok->type == SCC_TOK_ATOMIC;
// }

// /**
//  * @brief 解析类型限定符
//  */
// static scc_ast_decl_specifier_t parse_type_qualifier(scc_parser_t *parser,
//                                                      usize *offset) {
//     scc_ast_decl_specifier_t quals = {0};
//     const scc_lexer_tok_t *tok =
//         scc_lexer_stream_peek(parser->lex_stream, *offset);

//     switch (tok->type) {
//     case SCC_TOK_CONST:
//         quals.is_const = true;
//         (*offset)++;
//         break;
//     case SCC_TOK_RESTRICT:
//         quals.is_restrict = true;
//         (*offset)++;
//         break;
//     case SCC_TOK_VOLATILE:
//         quals.is_volatile = true;
//         (*offset)++;
//         break;
//     case SCC_TOK_ATOMIC:
//         quals.is_atomic = true;
//         (*offset)++;
//         break;
//     default:
//         // 不是限定符
//         break;
//     }

//     return quals;
// }

// /**
//  * @brief 解析类型限定符列表
//  */
// static scc_ast_decl_specifier_t parse_type_qualifier_list(scc_parser_t
// *parser,
//                                                           usize *offset) {
//     scc_ast_decl_specifier_t quals = {0};

//     while (true) {
//         const scc_lexer_tok_t *tok =
//             scc_lexer_stream_peek(parser->lex_stream, *offset);

//         if (!is_type_qualifier_token(tok)) {
//             break;
//         }

//         scc_ast_decl_specifier_t new_qual =
//             parse_type_qualifier(parser, offset);

//         // 合并限定符
//         quals.is_const = quals.is_const || new_qual.is_const;
//         quals.is_restrict = quals.is_restrict || new_qual.is_restrict;
//         quals.is_volatile = quals.is_volatile || new_qual.is_volatile;
//         quals.is_atomic = quals.is_atomic || new_qual.is_atomic;
//     }

//     return quals;
// }

// /**
//  * @brief 检查是否为类型说明符 token
//  */
// static cbool is_type_specifier_token(const scc_lexer_tok_t *tok) {
//     switch (tok->type) {
//     case SCC_TOK_VOID:
//     case SCC_TOK_CHAR:
//     case SCC_TOK_SHORT:
//     case SCC_TOK_INT:
//     case SCC_TOK_LONG:
//     case SCC_TOK_FLOAT:
//     case SCC_TOK_DOUBLE:
//     case SCC_TOK_SIGNED:
//     case SCC_TOK_UNSIGNED:
//     case SCC_TOK_BOOL:
//     case SCC_TOK_COMPLEX:
//     case SCC_TOK_STRUCT:
//     case SCC_TOK_UNION:
//     case SCC_TOK_ENUM:
//         return true;
//     default:
//         // 可能是 typedef 名称
//         return tok->type == SCC_TOK_IDENT;
//     }
// }

// /**
//  * @brief 解析类型说明符
//  */
// static scc_ast_type_t *parse_type_specifier(scc_parser_t *parser,
//                                             usize *offset) {
//     const scc_lexer_tok_t *tok =
//         scc_lexer_stream_peek(parser->lex_stream, *offset);

//     // 处理简单内置类型
//     if (tok->type == SCC_TOK_VOID) {
//         (*offset)++;
//         return create_builtin_type(TYPE_VOID, (scc_ast_decl_specifier_t){0});
//     } else if (tok->type == SCC_TOK_CHAR) {
//         (*offset)++;
//         return create_builtin_type(TYPE_CHAR, (scc_ast_decl_specifier_t){0});
//     } else if (tok->type == SCC_TOK_SHORT) {
//         (*offset)++;
//         return create_builtin_type(TYPE_SHORT,
//         (scc_ast_decl_specifier_t){0});
//     } else if (tok->type == SCC_TOK_INT) {
//         (*offset)++;
//         return create_builtin_type(TYPE_INT, (scc_ast_decl_specifier_t){0});
//     } else if (tok->type == SCC_TOK_LONG) {
//         // 检查是否为 long long
//         const scc_lexer_tok_t *next_tok =
//             scc_lexer_stream_peek(parser->lex_stream, *offset + 1);
//         if (next_tok->type == SCC_TOK_LONG) {
//             (*offset) += 2; // 跳过两个 long
//             return create_builtin_type(TYPE_LONG_LONG,
//                                        (scc_ast_decl_specifier_t){0});
//         } else {
//             (*offset)++;
//             return create_builtin_type(TYPE_LONG,
//                                        (scc_ast_decl_specifier_t){0});
//         }
//     } else if (tok->type == SCC_TOK_FLOAT) {
//         (*offset)++;
//         return create_builtin_type(TYPE_FLOAT,
//         (scc_ast_decl_specifier_t){0});
//     } else if (tok->type == SCC_TOK_DOUBLE) {
//         // 检查是否为 long double
//         const scc_lexer_tok_t *next_tok =
//             scc_lexer_stream_peek(parser->lex_stream, *offset + 1);
//         if (next_tok->type == SCC_TOK_LONG) {
//             (*offset) += 2; // 跳过 double long
//             return create_builtin_type(TYPE_LONG_DOUBLE,
//                                        (scc_ast_decl_specifier_t){0});
//         } else {
//             (*offset)++;
//             return create_builtin_type(TYPE_DOUBLE,
//                                        (scc_ast_decl_specifier_t){0});
//         }
//     } else if (tok->type == SCC_TOK_BOOL) {
//         (*offset)++;
//         return create_builtin_type(TYPE_BOOL, (scc_ast_decl_specifier_t){0});
//     } else if (tok->type == SCC_TOK_SIGNED || tok->type == SCC_TOK_UNSIGNED)
//     {
//         // signed/unsigned 需要与后续类型组合
//         // 这里简化处理，默认为 int
//         (*offset)++;
//         return create_builtin_type(TYPE_INT, (scc_ast_decl_specifier_t){0});
//     } else if (tok->type == SCC_TOK_COMPLEX) {
//         // _Complex 需要与浮点类型组合
//         // 这里简化处理
//         (*offset)++;
//         return create_builtin_type(TYPE_COMPLEX_FLOAT,
//                                    (scc_ast_decl_specifier_t){0});
//     }

//     // 处理结构体/联合体
//     if (tok->type == SCC_TOK_STRUCT || tok->type == SCC_TOK_UNION) {
//         return parse_struct_or_union_specifier(parser, offset);
//     }

//     // 处理枚举
//     if (tok->type == SCC_TOK_ENUM) {
//         return parse_enum_specifier(parser, offset);
//     }

//     // 处理 typedef 名称
//     if (tok->type == SCC_TOK_IDENT) {
//         // TODO
//         return null;
//         scc_ast_type_t *type =
//             (scc_ast_type_t *)scc_malloc(sizeof(scc_ast_type_t));
//         if (!type)
//             return null;

//         type->base.type = SCC_AST_TYPE_TYPEDEF;
//         type->typedef_type.name = tok->value.cstr.data;
//         type->typedef_type.underlying = null; // 需要从符号表解析

//         (*offset)++;
//         return type;
//     }

//     return null;
// }

// /**
//  * @brief 解析结构体或联合体说明符
//  */
// static scc_ast_type_t *parse_struct_or_union_specifier(scc_parser_t *parser,
//                                                        usize *offset) {
//     const scc_lexer_tok_t *tok =
//         scc_lexer_stream_peek(parser->lex_stream, *offset);
//     cbool is_struct = (tok->type == SCC_TOK_STRUCT);

//     (*offset)++; // 跳过 struct 或 union

//     scc_ast_type_t *type = (scc_ast_type_t
//     *)scc_malloc(sizeof(scc_ast_type_t)); if (!type)
//         return null;

//     type->base.type = is_struct ? SCC_AST_TYPE_STRUCT : SCC_AST_TYPE_UNION;
//     type->record.name = null;
//     scc_vec_init(type->record.fields);

//     // 检查是否有标识符
//     tok = scc_lexer_stream_peek(parser->lex_stream, *offset);
//     if (tok->type == SCC_TOK_IDENT) {
//         type->record.name = tok->value.cstr.data;
//         (*offset)++;
//         tok = scc_lexer_stream_peek(parser->lex_stream, *offset);
//     }

//     // 如果有 '{'，解析结构体定义
//     if (tok->type == SCC_TOK_L_BRACE) {
//         (*offset)++; // 跳过 '{'

//         // TODO: 解析 struct-declaration-list
//         // 这是一个复杂的子解析器，需要单独实现

//         // 临时：跳过所有声明直到遇到 '}'
//         while (true) {
//             tok = scc_lexer_stream_peek(parser->lex_stream, *offset);
//             if (tok->type == SCC_TOK_R_BRACE)
//                 break;
//             if (tok->type == SCC_TOK_EOF) {
//                 LOG_ERROR("Unclosed struct/union definition");
//                 scc_free(type);
//                 return null;
//             }
//             (*offset)++;
//         }

//         (*offset)++; // 跳过 '}'
//     }

//     return type;
// }

// /**
//  * @brief 解析枚举说明符
//  */
// static scc_ast_type_t *parse_enum_specifier(scc_parser_t *parser,
//                                             usize *offset) {
//     const scc_lexer_tok_t *tok =
//         scc_lexer_stream_peek(parser->lex_stream, *offset);
//     if (tok->type != SCC_TOK_ENUM)
//         return null;

//     (*offset)++; // 跳过 enum

//     scc_ast_type_t *type = (scc_ast_type_t
//     *)scc_malloc(sizeof(scc_ast_type_t)); if (!type)
//         return null;

//     type->base.type = SCC_AST_TYPE_ENUM;
//     type->enumeration.name = null;
//     scc_vec_init(type->enumeration.enumerators);

//     // 检查是否有标识符
//     tok = scc_lexer_stream_peek(parser->lex_stream, *offset);
//     if (tok->type == SCC_TOK_IDENT) {
//         type->enumeration.name = tok->value.cstr.data;
//         (*offset)++;
//         tok = scc_lexer_stream_peek(parser->lex_stream, *offset);
//     }

//     // 如果有 '{'，解析枚举定义
//     if (tok->type == SCC_TOK_L_BRACE) {
//         (*offset)++; // 跳过 '{'

//         // TODO: 解析 enumerator-list
//         // 这是一个复杂的子解析器，需要单独实现

//         // 临时：跳过所有枚举项直到遇到 '}'
//         while (true) {
//             tok = scc_lexer_stream_peek(parser->lex_stream, *offset);
//             if (tok->type == SCC_TOK_R_BRACE)
//                 break;
//             if (tok->type == SCC_TOK_EOF) {
//                 LOG_ERROR("Unclosed enum definition");
//                 scc_free(type);
//                 return null;
//             }
//             (*offset)++;
//         }

//         (*offset)++; // 跳过 '}'
//     }

//     return type;
// }

// /**
//  * @brief 解析指定符-限定符列表
//  */
// static scc_ast_type_t *parse_specifier_qualifier_list(scc_parser_t *parser,
//                                                       usize *offset) {
//     scc_ast_decl_specifier_t quals = {0};

//     // 收集类型限定符（可能出现在前面）
//     while (true) {
//         const scc_lexer_tok_t *tok =
//             scc_lexer_stream_peek(parser->lex_stream, *offset);

//         if (!is_type_qualifier_token(tok)) {
//             break;
//         }

//         scc_ast_decl_specifier_t new_quals =
//             parse_type_qualifier(parser, offset);
//         quals.is_const |= new_quals.is_const;
//         quals.is_restrict |= new_quals.is_restrict;
//         quals.is_volatile |= new_quals.is_volatile;
//         quals.is_atomic |= new_quals.is_atomic;
//     }

//     // 解析类型说明符
//     scc_ast_type_t *type_specifier = parse_type_specifier(parser, offset);
//     if (!type_specifier) {
//         // TODO
//         // LOG_ERROR("Expected type specifier");
//         return null;
//     }

//     // 收集可能出现在类型说明符后面的限定符
//     while (true) {
//         const scc_lexer_tok_t *tok =
//             scc_lexer_stream_peek(parser->lex_stream, *offset);

//         if (!is_type_qualifier_token(tok)) {
//             break;
//         }

//         scc_ast_decl_specifier_t new_quals =
//             parse_type_qualifier(parser, offset);
//         quals.is_const |= new_quals.is_const;
//         quals.is_restrict |= new_quals.is_restrict;
//         quals.is_volatile |= new_quals.is_volatile;
//         quals.is_atomic |= new_quals.is_atomic;
//     }

//     // 将限定符应用到类型上
//     if (type_specifier->base.type == SCC_AST_TYPE_BUILTIN) {
//         type_specifier->builtin.quals = quals;
//     } else if (type_specifier->base.type == SCC_AST_TYPE_POINTER) {
//         // 对于指针类型，这里的限定符应该应用到指针本身
//         type_specifier->pointer.quals = quals;
//     } else if (type_specifier->base.type == SCC_AST_TYPE_TYPEDEF) {
//         // typedef 类型可能也有限定符，但需要保存在其他地方
//         // 这里简化处理
//     }

//     return type_specifier;
// }

// /**
//  * @brief 解析指针
//  */
// static scc_ast_type_t *parse_pointer(scc_parser_t *parser, usize *offset) {
//     const scc_lexer_tok_t *tok =
//         scc_lexer_stream_peek(parser->lex_stream, *offset);

//     if (tok->type != SCC_TOK_MUL) {
//         return null; // 不是指针
//     }

//     (*offset)++; // 跳过 '*'

//     // 解析可选的类型限定符列表
//     scc_ast_decl_specifier_t ptr_quals =
//         parse_type_qualifier_list(parser, offset);

//     // 递归解析更多指针（多重指针）
//     scc_ast_type_t *inner_pointer = parse_pointer(parser, offset);

//     // 创建指针类型
//     scc_ast_type_t *ptr_type = create_pointer_type(null, ptr_quals);
//     if (!ptr_type)
//         return null;

//     if (inner_pointer) {
//         // 有更多指针，将它们链接起来
//         scc_ast_type_t *current = ptr_type;
//         while (current->base.type == SCC_AST_TYPE_POINTER &&
//                current->pointer.pointee &&
//                current->pointer.pointee->base.type == SCC_AST_TYPE_POINTER) {
//             current = current->pointer.pointee;
//         }
//         current->pointer.pointee = inner_pointer;
//     }

//     return ptr_type;
// }

// /**
//  * @brief 解析抽象声明符
//  */
// static scc_ast_type_t *parse_abstract_declarator(scc_parser_t *parser,
//                                                  usize *offset,
//                                                  scc_ast_type_t *base_type) {
//     // 解析可选的指针
//     scc_ast_type_t *ptr_type = parse_pointer(parser, offset);

//     if (ptr_type) {
//         // 将指针的 pointee 指向解析出的直接抽象声明符
//         scc_ast_type_t *direct_type =
//             parse_direct_abstract_declarator(parser, offset, base_type);

//         // 找到最内层的指针
//         scc_ast_type_t *current = ptr_type;
//         while (current->base.type == SCC_AST_TYPE_POINTER &&
//                current->pointer.pointee &&
//                current->pointer.pointee->base.type == SCC_AST_TYPE_POINTER) {
//             current = current->pointer.pointee;
//         }

//         if (current->base.type == SCC_AST_TYPE_POINTER) {
//             current->pointer.pointee = direct_type;
//         }

//         return ptr_type;
//     } else {
//         // 没有指针，直接解析直接抽象声明符
//         return parse_direct_abstract_declarator(parser, offset, base_type);
//     }
// }

// /**
//  * @brief 解析直接抽象声明符
//  */
// static scc_ast_type_t *
// parse_direct_abstract_declarator(scc_parser_t *parser, usize *offset,
//                                  scc_ast_type_t *base_type) {
//     scc_ast_type_t *current_type = base_type;

//     while (true) {
//         const scc_lexer_tok_t *tok =
//             scc_lexer_stream_peek(parser->lex_stream, *offset);

//         // 情况1: ( abstract-declarator )
//         if (tok->type == SCC_TOK_L_PAREN) {
//             (*offset)++; // 跳过 '('

//             // 解析括号内的抽象声明符
//             scc_ast_type_t *inner_type =
//                 parse_abstract_declarator(parser, offset, current_type);

//             // 期望右括号
//             tok = scc_lexer_stream_peek(parser->lex_stream, *offset);
//             if (tok->type != SCC_TOK_R_PAREN) {
//                 LOG_ERROR("Expected ')' after abstract-declarator");
//                 return current_type;
//             }
//             (*offset)++; // 跳过 ')'

//             current_type = inner_type;
//             continue;
//         }

//         // 情况2: 数组声明符 [ ... ]
//         if (tok->type == SCC_TOK_L_BRACKET) {
//             (*offset)++; // 跳过 '['

//             // 检查是否是 [ * ] (可变长度数组)
//             tok = scc_lexer_stream_peek(parser->lex_stream, *offset);
//             if (tok->type == SCC_TOK_MUL) {
//                 // 可变长度数组
//                 scc_ast_type_t *array_type =
//                     create_array_type(current_type, null);
//                 if (!array_type)
//                     return current_type;

//                 (*offset)++; // 跳过 '*'
//             } else {
//                 // 解析可选的 static 关键字
//                 cbool has_static = false;
//                 if (tok->type == SCC_TOK_STATIC) {
//                     has_static = true;
//                     (*offset)++;
//                 }

//                 // 解析可选的类型限定符列表
//                 parse_type_qualifier_list(parser, offset);
//                 tok = scc_lexer_stream_peek(parser->lex_stream, *offset);

//                 // 如果之前没有 static，但有限定符，再检查一次 static
//                 if (!has_static && tok->type == SCC_TOK_STATIC) {
//                     has_static = true;
//                     (*offset)++;
//                     tok = scc_lexer_stream_peek(parser->lex_stream, *offset);
//                 }

//                 // 解析可选的赋值表达式（数组大小）
//                 scc_ast_expr_t *size_expr = null;
//                 if (tok->type != SCC_TOK_R_BRACKET) {
//                     // TODO: 解析 assignment-expression
//                     // 简化：设置 size 为 null
//                     size_expr = null;

//                     // 跳过表达式
//                     while (tok->type != SCC_TOK_R_BRACKET &&
//                            tok->type != SCC_TOK_EOF) {
//                         (*offset)++;
//                         tok =
//                             scc_lexer_stream_peek(parser->lex_stream,
//                             *offset);
//                     }
//                 }

//                 scc_ast_type_t *array_type =
//                     create_array_type(current_type, size_expr);
//                 if (!array_type)
//                     return current_type;

//                 current_type = array_type;
//             }

//             // 期望右括号
//             tok = scc_lexer_stream_peek(parser->lex_stream, *offset);
//             if (tok->type != SCC_TOK_R_BRACKET) {
//                 LOG_ERROR("Expected ']' after array declarator");
//                 return current_type;
//             }
//             (*offset)++; // 跳过 ']'
//             continue;
//         }

//         // 情况3: 函数声明符 ( parameter-type-list(opt) )
//         if (tok->type == SCC_TOK_L_PAREN) {
//             (*offset)++; // 跳过 '('

//             // 检查是否为空参数列表 ()
//             tok = scc_lexer_stream_peek(parser->lex_stream, *offset);
//             if (tok->type == SCC_TOK_R_PAREN) {
//                 // 空参数列表
//                 (*offset)++; // 跳过 ')'
//                 scc_ast_type_t *func_type = create_function_type(
//                     current_type, (scc_ast_type_vec_t){0}, false);
//                 if (!func_type)
//                     return current_type;
//                 current_type = func_type;
//                 continue;
//             } else if (tok->type == SCC_TOK_VOID) {
//                 // void 参数列表
//                 (*offset)++; // 跳过 void
//                 tok = scc_lexer_stream_peek(parser->lex_stream, *offset);
//                 if (tok->type == SCC_TOK_R_PAREN) {
//                     (*offset)++; // 跳过 ')'
//                     scc_ast_type_vec_t param_types;
//                     scc_vec_init(param_types);
//                     scc_ast_type_t *func_type =
//                         create_function_type(current_type, param_types,
//                         false);
//                     if (!func_type)
//                         return current_type;
//                     current_type = func_type;
//                     continue;
//                 } else {
//                     LOG_ERROR("Expected ')' after void parameter list");
//                     return current_type;
//                 }
//             } else {
//                 // TODO: 解析 parameter-type-list
//                 // 这是一个复杂的子解析器，需要单独实现

//                 scc_ast_type_vec_t param_types;
//                 scc_vec_init(param_types);
//                 cbool is_variadic = false;

//                 // 临时：跳过所有参数直到遇到 ')' 或 '...'
//                 while (true) {
//                     tok = scc_lexer_stream_peek(parser->lex_stream, *offset);
//                     if (tok->type == SCC_TOK_R_PAREN)
//                         break;
//                     if (tok->type == SCC_TOK_ELLIPSIS) {
//                         is_variadic = true;
//                         (*offset)++;
//                         break;
//                     }
//                     if (tok->type == SCC_TOK_EOF) {
//                         LOG_ERROR("Unclosed function parameter list");
//                         return current_type;
//                     }
//                     (*offset)++;
//                 }

//                 tok = scc_lexer_stream_peek(parser->lex_stream, *offset);
//                 if (tok->type == SCC_TOK_R_PAREN) {
//                     (*offset)++; // 跳过 ')'
//                 }

//                 scc_ast_type_t *func_type = create_function_type(
//                     current_type, param_types, is_variadic);
//                 if (!func_type)
//                     return current_type;
//                 current_type = func_type;
//                 continue;
//             }
//         }

//         // 没有更多的直接抽象声明符
//         break;
//     }

//     return current_type;
// }

// // 提供类型检查接口
// cbool scc_ast_type_is_builtin(const scc_ast_type_t *type) {
//     return type && type->base.type == SCC_AST_TYPE_BUILTIN;
// }

// cbool scc_ast_type_is_pointer(const scc_ast_type_t *type) {
//     return type && type->base.type == SCC_AST_TYPE_POINTER;
// }

// cbool scc_ast_type_is_array(const scc_ast_type_t *type) {
//     return type && type->base.type == SCC_AST_TYPE_ARRAY;
// }

// cbool scc_ast_type_is_function(const scc_ast_type_t *type) {
//     return type && type->base.type == SCC_AST_TYPE_FUNCTION;
// }

// cbool scc_ast_type_is_struct(const scc_ast_type_t *type) {
//     return type && type->base.type == SCC_AST_TYPE_STRUCT;
// }

// cbool scc_ast_type_is_union(const scc_ast_type_t *type) {
//     return type && type->base.type == SCC_AST_TYPE_UNION;
// }

// cbool scc_ast_type_is_enum(const scc_ast_type_t *type) {
//     return type && type->base.type == SCC_AST_TYPE_ENUM;
// }

// cbool scc_ast_type_is_typedef(const scc_ast_type_t *type) {
//     return type && type->base.type == SCC_AST_TYPE_TYPEDEF;
// }

// // 获取内置类型
// scc_ast_builtin_type_t scc_ast_type_get_builtin(const scc_ast_type_t *type) {
//     if (!scc_ast_type_is_builtin(type))
//         return TYPE_VOID;
//     return type->builtin.type;
// }

// // 获取指针指向的类型
// scc_ast_type_t *scc_ast_type_get_pointee(const scc_ast_type_t *type) {
//     if (!scc_ast_type_is_pointer(type))
//         return null;
//     return type->pointer.pointee;
// }

// // 获取数组元素类型
// scc_ast_type_t *scc_ast_type_get_element(const scc_ast_type_t *type) {
//     if (!scc_ast_type_is_array(type))
//         return null;
//     return type->array.element;
// }

// // 获取函数返回类型
// scc_ast_type_t *scc_ast_type_get_return(const scc_ast_type_t *type) {
//     if (!scc_ast_type_is_function(type))
//         return null;
//     return type->function.return_type;
// }

// // 获取类型限定符
// scc_ast_decl_specifier_t scc_ast_type_get_quals(const scc_ast_type_t *type) {
//     if (!type)
//         return (scc_ast_decl_specifier_t){0};

//     switch (type->base.type) {
//     case SCC_AST_TYPE_BUILTIN:
//         return type->builtin.quals;
//     case SCC_AST_TYPE_POINTER:
//         return type->pointer.quals;
//     default:
//         return (scc_ast_decl_specifier_t){0};
//     }
// }
