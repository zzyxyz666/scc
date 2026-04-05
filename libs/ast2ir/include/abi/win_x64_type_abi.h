#ifndef __SCC_WIN_X64_TYPE_ABI_H__
#define __SCC_WIN_X64_TYPE_ABI_H__

#include "../scc_type_abi.h"

/**
 * @brief Windows x64 ABI Type
 * @details
 * https://learn.microsoft.com/zh-cn/cpp/build/x64-software-conventions?view=msvc-180
 */
static const scc_type_abi_t scc_win_x64_type_abi[] = {
    {
        .ast_type = SCC_AST_BUILTIN_TYPE_UNKNOWN,
        .ir_type = SCC_IR_TYPE_unknown,
        .size = 0,
        .alignment = 0,
    },
    {
        .ast_type = SCC_AST_BUILTIN_TYPE_VOID,
        .ir_type = SCC_IR_TYPE_void,
        .size = 0,
        .alignment = 0,
    },
    {
        .ast_type = SCC_AST_BUILTIN_TYPE_BOOL,
        .ir_type = SCC_IR_TYPE_u8,
        .size = 1,
        .alignment = 1,
    },
    {
        .ast_type = SCC_AST_BUILTIN_TYPE_CHAR,
        .ir_type = SCC_IR_TYPE_i8,
        .size = 1,
        .alignment = 1,
    },
    {
        .ast_type = SCC_AST_BUILTIN_TYPE_SIGNED_CHAR,
        .ir_type = SCC_IR_TYPE_i8,
        .size = 1,
        .alignment = 1,
    },
    {
        .ast_type = SCC_AST_BUILTIN_TYPE_UNSIGNED_CHAR,
        .ir_type = SCC_IR_TYPE_u8,
        .size = 1,
        .alignment = 1,
    },
    {
        .ast_type = SCC_AST_BUILTIN_TYPE_SHORT,
        .ir_type = SCC_IR_TYPE_i16,
        .size = 2,
        .alignment = 2,
    },
    {
        .ast_type = SCC_AST_BUILTIN_TYPE_SIGNED_SHORT,
        .ir_type = SCC_IR_TYPE_i16,
        .size = 2,
        .alignment = 2,
    },
    {
        .ast_type = SCC_AST_BUILTIN_TYPE_UNSIGNED_SHORT,
        .ir_type = SCC_IR_TYPE_u16,
        .size = 2,
        .alignment = 2,
    },
    {
        .ast_type = SCC_AST_BUILTIN_TYPE_INT,
        .ir_type = SCC_IR_TYPE_i32,
        .size = 4,
        .alignment = 4,
    },
    {
        .ast_type = SCC_AST_BUILTIN_TYPE_SIGNED_INT,
        .ir_type = SCC_IR_TYPE_i32,
        .size = 4,
        .alignment = 4,
    },
    {
        .ast_type = SCC_AST_BUILTIN_TYPE_UNSIGNED_INT,
        .ir_type = SCC_IR_TYPE_u32,
        .size = 4,
        .alignment = 4,
    },
    {
        .ast_type = SCC_AST_BUILTIN_TYPE_LONG,
        .ir_type = SCC_IR_TYPE_i32,
        .size = 4,
        .alignment = 4,
    },
    {
        .ast_type = SCC_AST_BUILTIN_TYPE_SIGNED_LONG,
        .ir_type = SCC_IR_TYPE_i32,
        .size = 4,
        .alignment = 4,
    },
    {
        .ast_type = SCC_AST_BUILTIN_TYPE_UNSIGNED_LONG,
        .ir_type = SCC_IR_TYPE_u32,
        .size = 4,
        .alignment = 4,
    },
    {
        .ast_type = SCC_AST_BUILTIN_TYPE_LONG_LONG,
        .ir_type = SCC_IR_TYPE_i64,
        .size = 8,
        .alignment = 8,
    },
    {
        .ast_type = SCC_AST_BUILTIN_TYPE_SIGNED_LONG_LONG,
        .ir_type = SCC_IR_TYPE_i64,
        .size = 8,
        .alignment = 8,
    },
    {
        .ast_type = SCC_AST_BUILTIN_TYPE_UNSIGNED_LONG_LONG,
        .ir_type = SCC_IR_TYPE_i64,
        .size = 8,
        .alignment = 8,
    },
    {
        .ast_type = SCC_AST_BUILTIN_TYPE_FLOAT,
        .ir_type = SCC_IR_TYPE_f32,
        .size = 4,
        .alignment = 4,
    },
    {
        .ast_type = SCC_AST_BUILTIN_TYPE_DOUBLE,
        .ir_type = SCC_IR_TYPE_f64,
        .size = 8,
        .alignment = 8,
    },
    {
        // nullptr
        .ast_type = SCC_AST_BUILTIN_TYPE_UNKNOWN,
        .ir_type = SCC_IR_TYPE_unknown,
        .size = 0,
        .alignment = 0,
    },
};

#endif /* __SCC_WIN_X64_TYPE_ABI_H__ */
