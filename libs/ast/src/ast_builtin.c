#include <ast_builtin.h>

#define SCC_AST_BUILTIN_TYPE_HEADER                                            \
    .base.type = SCC_AST_TYPE_BUILTIN, .base.loc.col = 0, .base.loc.line = 0,  \
    .base.loc.name = "__scc_ast_builtin_type", .base.loc.offset = 0

// va_list
scc_ast_type_t scc_ast_builtin_type_va_list = {
    SCC_AST_BUILTIN_TYPE_HEADER,
    .builtin.type = SCC_AST_BUILTIN_TYPE_VA_LIST,
};

scc_ast_type_t scc_ast_builtin_type_void = {
    SCC_AST_BUILTIN_TYPE_HEADER,
    .builtin.type = SCC_AST_BUILTIN_TYPE_VOID,
};

scc_ast_type_t scc_ast_builtin_type_bool = {
    SCC_AST_BUILTIN_TYPE_HEADER,
    .builtin.type = SCC_AST_BUILTIN_TYPE_BOOL,
};

scc_ast_type_t scc_ast_builtin_type_char = {
    SCC_AST_BUILTIN_TYPE_HEADER,
    .builtin.type = SCC_AST_BUILTIN_TYPE_CHAR,
};

scc_ast_type_t scc_ast_builtin_type_short = {
    SCC_AST_BUILTIN_TYPE_HEADER,
    .builtin.type = SCC_AST_BUILTIN_TYPE_SHORT,
};

scc_ast_type_t scc_ast_builtin_type_int = {
    SCC_AST_BUILTIN_TYPE_HEADER,
    .builtin.type = SCC_AST_BUILTIN_TYPE_INT,
};

scc_ast_type_t scc_ast_builtin_type_long = {
    SCC_AST_BUILTIN_TYPE_HEADER,
    .builtin.type = SCC_AST_BUILTIN_TYPE_LONG,
};

scc_ast_type_t scc_ast_builtin_type_long_long = {
    SCC_AST_BUILTIN_TYPE_HEADER,
    .builtin.type = SCC_AST_BUILTIN_TYPE_LONG_LONG,
};

// unsigned 类型
scc_ast_type_t scc_ast_builtin_type_unsigned_char = {
    SCC_AST_BUILTIN_TYPE_HEADER,
    .builtin.type = SCC_AST_BUILTIN_TYPE_UNSIGNED_CHAR,
};

scc_ast_type_t scc_ast_builtin_type_unsigned_short = {
    SCC_AST_BUILTIN_TYPE_HEADER,
    .builtin.type = SCC_AST_BUILTIN_TYPE_UNSIGNED_SHORT,
};

scc_ast_type_t scc_ast_builtin_type_unsigned_int = {
    SCC_AST_BUILTIN_TYPE_HEADER,
    .builtin.type = SCC_AST_BUILTIN_TYPE_UNSIGNED_INT,
};

scc_ast_type_t scc_ast_builtin_type_unsigned_long = {
    SCC_AST_BUILTIN_TYPE_HEADER,
    .builtin.type = SCC_AST_BUILTIN_TYPE_UNSIGNED_LONG,
};

scc_ast_type_t scc_ast_builtin_type_unsigned_long_long = {
    SCC_AST_BUILTIN_TYPE_HEADER,
    .builtin.type = SCC_AST_BUILTIN_TYPE_UNSIGNED_LONG_LONG,
};

// signed 类型（实际上与默认相同，但为了完整性）
scc_ast_type_t scc_ast_builtin_type_signed_char = {
    SCC_AST_BUILTIN_TYPE_HEADER,
    .builtin.type = SCC_AST_BUILTIN_TYPE_SIGNED_CHAR,
};

scc_ast_type_t scc_ast_builtin_type_signed_short = {
    SCC_AST_BUILTIN_TYPE_HEADER,
    .builtin.type = SCC_AST_BUILTIN_TYPE_SIGNED_SHORT,
};

scc_ast_type_t scc_ast_builtin_type_signed_int = {
    SCC_AST_BUILTIN_TYPE_HEADER,
    .builtin.type = SCC_AST_BUILTIN_TYPE_SIGNED_INT,
};

scc_ast_type_t scc_ast_builtin_type_signed_long = {
    SCC_AST_BUILTIN_TYPE_HEADER,
    .builtin.type = SCC_AST_BUILTIN_TYPE_SIGNED_LONG,
};

scc_ast_type_t scc_ast_builtin_type_signed_long_long = {
    SCC_AST_BUILTIN_TYPE_HEADER,
    .builtin.type = SCC_AST_BUILTIN_TYPE_SIGNED_LONG_LONG,
};

scc_ast_type_t scc_ast_builtin_type_float = {
    SCC_AST_BUILTIN_TYPE_HEADER,
    .builtin.type = SCC_AST_BUILTIN_TYPE_FLOAT,
};

scc_ast_type_t scc_ast_builtin_type_double = {
    SCC_AST_BUILTIN_TYPE_HEADER,
    .builtin.type = SCC_AST_BUILTIN_TYPE_DOUBLE,
};

scc_ast_type_t scc_ast_builtin_type_long_double = {
    SCC_AST_BUILTIN_TYPE_HEADER,
    .builtin.type = SCC_AST_BUILTIN_TYPE_LONG_DOUBLE,
};

scc_ast_type_t scc_ast_builtin_type_complex_float = {
    SCC_AST_BUILTIN_TYPE_HEADER,
    .builtin.type = SCC_AST_BUILTIN_TYPE_COMPLEX_FLOAT,
};

scc_ast_type_t scc_ast_builtin_type_complex_double = {
    SCC_AST_BUILTIN_TYPE_HEADER,
    .builtin.type = SCC_AST_BUILTIN_TYPE_COMPLEX_DOUBLE,
};

scc_ast_type_t scc_ast_builtin_type_complex_long_double = {
    SCC_AST_BUILTIN_TYPE_HEADER,
    .builtin.type = SCC_AST_BUILTIN_TYPE_COMPLEX_LONG_DOUBLE,
};
