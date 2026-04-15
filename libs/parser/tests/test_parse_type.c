void init_func(void);
#define TEST_INIT init_func()

#include "parser_test.h"

static scc_ast_type_t int_type;
static scc_ast_type_t char_type;
static scc_ast_type_t void_type;
static scc_ast_type_t pointer_int_type;
static scc_ast_type_t pointer_char_type;
static scc_ast_type_t pointer_void_type;
static scc_ast_type_t pointer_pointer_int_type;

void init_func(void) {
    scc_ast_type_builtin_init(&int_type, SCC_AST_BUILTIN_TYPE_INT,
                              scc_pos_create());
    scc_ast_type_builtin_init(&char_type, SCC_AST_BUILTIN_TYPE_CHAR,
                              scc_pos_create());
    scc_ast_type_builtin_init(&void_type, SCC_AST_BUILTIN_TYPE_VOID,
                              scc_pos_create());
    scc_ast_type_pointer_init(&pointer_int_type, &int_type, scc_pos_create());
    scc_ast_type_pointer_init(&pointer_char_type, &char_type, scc_pos_create());
    scc_ast_type_pointer_init(&pointer_void_type, &void_type, scc_pos_create());
    scc_ast_type_pointer_init(&pointer_pointer_int_type, &pointer_int_type,
                              scc_pos_create());
}

static void test_builtin_type(void) {
#define CHECK_BUILTIN_TYPE(type, str)                                          \
    do {                                                                       \
        scc_ast_type_t builtin_type;                                           \
        scc_ast_type_builtin_init(&builtin_type, type, scc_pos_create());      \
        SCC_CHECK_AST(&builtin_type.base, str, scc_parse_type_name);           \
    } while (0)

    // CHECK_BUILTIN_TYPE(SCC_AST_BUILTIN_TYPE_VA_LIST, "...");
    CHECK_BUILTIN_TYPE(SCC_AST_BUILTIN_TYPE_VOID, "void");
    CHECK_BUILTIN_TYPE(SCC_AST_BUILTIN_TYPE_BOOL, "bool");
    CHECK_BUILTIN_TYPE(SCC_AST_BUILTIN_TYPE_CHAR, "char");
    CHECK_BUILTIN_TYPE(SCC_AST_BUILTIN_TYPE_SHORT, "short");
    CHECK_BUILTIN_TYPE(SCC_AST_BUILTIN_TYPE_INT, "int");
    CHECK_BUILTIN_TYPE(SCC_AST_BUILTIN_TYPE_LONG, "long");
    CHECK_BUILTIN_TYPE(SCC_AST_BUILTIN_TYPE_LONG, "long int");
    CHECK_BUILTIN_TYPE(SCC_AST_BUILTIN_TYPE_LONG_LONG, "long long");
    CHECK_BUILTIN_TYPE(SCC_AST_BUILTIN_TYPE_LONG_LONG, "long long int");
    CHECK_BUILTIN_TYPE(SCC_AST_BUILTIN_TYPE_UNSIGNED_CHAR, "unsigned char");
    CHECK_BUILTIN_TYPE(SCC_AST_BUILTIN_TYPE_UNSIGNED_SHORT, "unsigned short");
    CHECK_BUILTIN_TYPE(SCC_AST_BUILTIN_TYPE_UNSIGNED_INT, "unsigned int");
    CHECK_BUILTIN_TYPE(SCC_AST_BUILTIN_TYPE_UNSIGNED_INT, "unsigned");
    CHECK_BUILTIN_TYPE(SCC_AST_BUILTIN_TYPE_UNSIGNED_LONG, "unsigned long");
    CHECK_BUILTIN_TYPE(SCC_AST_BUILTIN_TYPE_UNSIGNED_LONG, "unsigned long int");
    CHECK_BUILTIN_TYPE(SCC_AST_BUILTIN_TYPE_UNSIGNED_LONG_LONG,
                       "unsigned long long");
    CHECK_BUILTIN_TYPE(SCC_AST_BUILTIN_TYPE_UNSIGNED_LONG_LONG,
                       "unsigned long long int");
    CHECK_BUILTIN_TYPE(SCC_AST_BUILTIN_TYPE_SIGNED_CHAR, "signed char");
    CHECK_BUILTIN_TYPE(SCC_AST_BUILTIN_TYPE_SIGNED_SHORT, "signed short");
    CHECK_BUILTIN_TYPE(SCC_AST_BUILTIN_TYPE_SIGNED_INT, "signed int");
    CHECK_BUILTIN_TYPE(SCC_AST_BUILTIN_TYPE_SIGNED_INT, "signed");
    CHECK_BUILTIN_TYPE(SCC_AST_BUILTIN_TYPE_SIGNED_LONG, "signed long");
    CHECK_BUILTIN_TYPE(SCC_AST_BUILTIN_TYPE_SIGNED_LONG, "signed long int");
    CHECK_BUILTIN_TYPE(SCC_AST_BUILTIN_TYPE_SIGNED_LONG_LONG,
                       "signed long long");
    CHECK_BUILTIN_TYPE(SCC_AST_BUILTIN_TYPE_SIGNED_LONG_LONG,
                       "signed long long int");
    CHECK_BUILTIN_TYPE(SCC_AST_BUILTIN_TYPE_FLOAT, "float");
    CHECK_BUILTIN_TYPE(SCC_AST_BUILTIN_TYPE_DOUBLE, "double");
    CHECK_BUILTIN_TYPE(SCC_AST_BUILTIN_TYPE_LONG_DOUBLE, "long double");
    CHECK_BUILTIN_TYPE(SCC_AST_BUILTIN_TYPE_COMPLEX_FLOAT, "complex float");
    CHECK_BUILTIN_TYPE(SCC_AST_BUILTIN_TYPE_COMPLEX_DOUBLE, "complex double");
    CHECK_BUILTIN_TYPE(SCC_AST_BUILTIN_TYPE_COMPLEX_LONG_DOUBLE,
                       "complex long double");
#undef CHECK_BUILTIN_TYPE
}

static void test_pointer_type(void) {
    TEST_CASE("simple pointer");
    // int *
    SCC_CHECK_AST(&pointer_int_type.base, "int *", scc_parse_type_name);
    // int **
    SCC_CHECK_AST(&pointer_pointer_int_type.base, "int **",
                  scc_parse_type_name);
    // int ***  (需要临时构建)
    {
        scc_ast_type_t ptr_ptr_ptr_int;
        scc_ast_type_pointer_init(&ptr_ptr_ptr_int, &pointer_pointer_int_type,
                                  scc_pos_create());
        SCC_CHECK_AST(&ptr_ptr_ptr_int.base, "int ***", scc_parse_type_name);
    }
}

static void test_array_type(void) {
    scc_ast_expr_t size_5, size_3;

    TEST_CASE("fixed size array");
    {
        // int [5]
        scc_ast_expr_literal_int_init(&size_5, "5", false, scc_pos_create());
        scc_ast_type_t array_5_int;
        scc_ast_type_array_init(&array_5_int, &int_type, &size_5,
                                scc_pos_create());
        SCC_CHECK_AST(&array_5_int.base, "int [5]", scc_parse_type_name);
    }

    TEST_CASE("incomplete array");
    {
        // int []
        scc_ast_type_t array_unknown_int;
        scc_ast_type_array_init(&array_unknown_int, &int_type, nullptr,
                                scc_pos_create());
        SCC_CHECK_AST(&array_unknown_int.base, "int []", scc_parse_type_name);
    }

    TEST_CASE("multidimensional array");
    {
        // int [5][3]
        scc_ast_expr_literal_int_init(&size_5, "5", false, scc_pos_create());
        scc_ast_expr_literal_int_init(&size_3, "3", false, scc_pos_create());

        scc_ast_type_t inner_array;
        scc_ast_type_array_init(&inner_array, &int_type, &size_3,
                                scc_pos_create());

        scc_ast_type_t outer_array;
        scc_ast_type_array_init(&outer_array, &inner_array, &size_5,
                                scc_pos_create());
        SCC_CHECK_AST(&outer_array.base, "int [5][3]", scc_parse_type_name);
    }

    TEST_CASE("pointer to array");
    {
        // int (*)[5]
        scc_ast_expr_literal_int_init(&size_5, "5", false, scc_pos_create());

        scc_ast_type_t array_5_int;
        scc_ast_type_array_init(&array_5_int, &int_type, &size_5,
                                scc_pos_create());

        scc_ast_type_t ptr_to_array;
        scc_ast_type_pointer_init(&ptr_to_array, &array_5_int,
                                  scc_pos_create());
        SCC_CHECK_AST(&ptr_to_array.base, "int (*)[5]", scc_parse_type_name);
    }

    TEST_CASE("array of pointers");
    {
        // int *[5]
        scc_ast_expr_literal_int_init(&size_5, "5", false, scc_pos_create());

        scc_ast_type_t array_of_ptr;
        scc_ast_type_array_init(&array_of_ptr, &pointer_int_type, &size_5,
                                scc_pos_create());
        SCC_CHECK_AST(&array_of_ptr.base, "int *[5]", scc_parse_type_name);
    }
}

static void test_function_type(void) {
    TEST_CASE("function with no parameters (old-style)");
    {
        // int ()
        scc_ast_type_t func_type;
        scc_ast_type_function_init(&func_type, &int_type, nullptr,
                                   scc_pos_create());
        SCC_CHECK_AST(&func_type.base, "int ()", scc_parse_type_name);
    }

    TEST_CASE("function with void parameter");
    {
        // int (void)
        scc_ast_decl_t void_param;
        scc_ast_decl_param_init(&void_param, &void_type, nullptr, 0,
                                scc_pos_create());

        scc_ast_decl_vec_t params;
        scc_vec_init(params);
        scc_vec_push(params, &void_param);

        scc_ast_type_t func_type;
        scc_ast_type_function_init(&func_type, &int_type, &params,
                                   scc_pos_create());
        SCC_CHECK_AST(&func_type.base, "int (void)", scc_parse_type_name);
    }

    TEST_CASE("function with parameters");
    {
        // int (int, float)
        scc_ast_type_t float_type;
        scc_ast_type_builtin_init(&float_type, SCC_AST_BUILTIN_TYPE_FLOAT,
                                  scc_pos_create());

        scc_ast_decl_t param_int, param_float;
        scc_ast_decl_param_init(&param_int, &int_type, nullptr, 0,
                                scc_pos_create());
        scc_ast_decl_param_init(&param_float, &float_type, nullptr, 1,
                                scc_pos_create());

        scc_ast_decl_vec_t params;
        scc_vec_init(params);
        scc_vec_push(params, &param_int);
        scc_vec_push(params, &param_float);

        scc_ast_type_t func_type;
        scc_ast_type_function_init(&func_type, &int_type, &params,
                                   scc_pos_create());
        SCC_CHECK_AST(&func_type.base, "int (int, float)", scc_parse_type_name);
    }

    TEST_CASE("function with variadic parameters");
    {
        // int (int, ...)
        scc_ast_type_t va_list_type;
        scc_ast_type_builtin_init(&va_list_type, SCC_AST_BUILTIN_TYPE_VA_LIST,
                                  scc_pos_create());

        scc_ast_decl_t param_int, param_var;
        scc_ast_decl_param_init(&param_int, &int_type, nullptr, 0,
                                scc_pos_create());
        scc_ast_decl_param_init(&param_var, &va_list_type, "...", 1,
                                scc_pos_create());

        scc_ast_decl_vec_t params;
        scc_vec_init(params);
        scc_vec_push(params, &param_int);
        scc_vec_push(params, &param_var);

        scc_ast_type_t func_type;
        scc_ast_type_function_init(&func_type, &int_type, &params,
                                   scc_pos_create());
        SCC_CHECK_AST(&func_type.base, "int (int, ...)", scc_parse_type_name);
    }

    TEST_CASE("function returning pointer");
    {
        // int *()
        scc_ast_type_t func_type;
        scc_ast_type_function_init(&func_type, &pointer_int_type, nullptr,
                                   scc_pos_create());
        SCC_CHECK_AST(&func_type.base, "int *()", scc_parse_type_name);
    }

    TEST_CASE("pointer to function");
    {
        // int (*)(void)
        scc_ast_decl_t void_param;
        scc_ast_decl_param_init(&void_param, &void_type, nullptr, 0,
                                scc_pos_create());

        scc_ast_decl_vec_t params;
        scc_vec_init(params);
        scc_vec_push(params, &void_param);

        scc_ast_type_t func_type;
        scc_ast_type_function_init(&func_type, &int_type, &params,
                                   scc_pos_create());

        scc_ast_type_t ptr_to_func;
        scc_ast_type_pointer_init(&ptr_to_func, &func_type, scc_pos_create());
        SCC_CHECK_AST(&ptr_to_func.base, "int (*)(void)", scc_parse_type_name);
    }
}

static void test_struct_union_type(void) {
    TEST_CASE("struct tag (incomplete)");
    {
        // struct S
        scc_ast_type_t struct_type;
        scc_ast_type_struct_init(&struct_type, "S", nullptr, scc_pos_create());
        SCC_CHECK_AST(&struct_type.base, "struct S", scc_parse_type_name);
    }

    TEST_CASE("union tag (incomplete)");
    {
        // union U
        scc_ast_type_t union_type;
        scc_ast_type_union_init(&union_type, "U", nullptr, scc_pos_create());
        SCC_CHECK_AST(&union_type.base, "union U", scc_parse_type_name);
    }

    TEST_CASE("anonymous struct definition");
    {
        // struct { int x; }
        scc_ast_decl_t field_x;
        scc_ast_decl_val_init(&field_x, &int_type, "x", nullptr,
                              scc_pos_create());

        scc_ast_decl_vec_t fields;
        scc_vec_init(fields);
        scc_vec_push(fields, &field_x);

        scc_ast_decl_t struct_decl;
        scc_ast_decl_struct_init(&struct_decl, nullptr, &fields,
                                 scc_pos_create());

        scc_ast_type_t struct_type;
        scc_ast_type_struct_init(&struct_type, nullptr, &struct_decl,
                                 scc_pos_create());
        SCC_CHECK_AST(&struct_type.base, "struct { int x; }",
                      scc_parse_type_name);
    }

    TEST_CASE("named struct definition");
    {
        // struct S { int x; }
        scc_ast_decl_t field_x;
        scc_ast_decl_val_init(&field_x, &int_type, "x", nullptr,
                              scc_pos_create());

        scc_ast_decl_vec_t fields;
        scc_vec_init(fields);
        scc_vec_push(fields, &field_x);

        scc_ast_decl_t struct_decl;
        scc_ast_decl_struct_init(&struct_decl, "S", &fields, scc_pos_create());

        scc_ast_type_t struct_type;
        scc_ast_type_struct_init(&struct_type, "S", &struct_decl,
                                 scc_pos_create());
        SCC_CHECK_AST(&struct_type.base, "struct S { int x; }",
                      scc_parse_type_name);
    }

    TEST_CASE("union definition");
    {
        // union { int a; float b; }
        scc_ast_type_t float_type;
        scc_ast_type_builtin_init(&float_type, SCC_AST_BUILTIN_TYPE_FLOAT,
                                  scc_pos_create());

        scc_ast_decl_t field_a, field_b;
        scc_ast_decl_val_init(&field_a, &int_type, "a", nullptr,
                              scc_pos_create());
        scc_ast_decl_val_init(&field_b, &float_type, "b", nullptr,
                              scc_pos_create());

        scc_ast_decl_vec_t fields;
        scc_vec_init(fields);
        scc_vec_push(fields, &field_a);
        scc_vec_push(fields, &field_b);

        scc_ast_decl_t union_decl;
        scc_ast_decl_union_init(&union_decl, nullptr, &fields,
                                scc_pos_create());

        scc_ast_type_t union_type;
        scc_ast_type_union_init(&union_type, nullptr, &union_decl,
                                scc_pos_create());
        SCC_CHECK_AST(&union_type.base, "union { int a; float b; }",
                      scc_parse_type_name);
    }
}

static void test_enum_type(void) {
    TEST_CASE("enum tag (incomplete)");
    {
        // enum E
        scc_ast_type_t enum_type;
        scc_ast_type_enum_init(&enum_type, "E", nullptr, scc_pos_create());
        SCC_CHECK_AST(&enum_type.base, "enum E", scc_parse_type_name);
    }

    TEST_CASE("anonymous enum definition");
    {
        // enum { RED, GREEN, BLUE }
        scc_ast_type_t enum_type;

        scc_ast_decl_t red, green, blue;
        scc_ast_decl_val_init(&red, &enum_type, "RED", nullptr,
                              scc_pos_create());
        scc_ast_decl_val_init(&green, &enum_type, "GREEN", nullptr,
                              scc_pos_create());
        scc_ast_decl_val_init(&blue, &enum_type, "BLUE", nullptr,
                              scc_pos_create());

        scc_ast_decl_vec_t enumerators;
        scc_vec_init(enumerators);
        scc_vec_push(enumerators, &red);
        scc_vec_push(enumerators, &green);
        scc_vec_push(enumerators, &blue);

        scc_ast_decl_t enum_decl;
        scc_ast_decl_enum_init(&enum_decl, nullptr, &enumerators,
                               scc_pos_create());

        scc_ast_type_enum_init(&enum_type, nullptr, &enum_decl,
                               scc_pos_create());
        SCC_CHECK_AST(&enum_type.base, "enum { RED, GREEN, BLUE }",
                      scc_parse_type_name);
    }

    TEST_CASE("named enum definition");
    {
        // enum E { RED, GREEN, BLUE, }
        scc_ast_type_t enum_type;

        scc_ast_decl_t red, green, blue;
        scc_ast_decl_val_init(&red, &enum_type, "RED", nullptr,
                              scc_pos_create());
        scc_ast_decl_val_init(&green, &enum_type, "GREEN", nullptr,
                              scc_pos_create());
        scc_ast_decl_val_init(&blue, &enum_type, "BLUE", nullptr,
                              scc_pos_create());

        scc_ast_decl_vec_t enumerators;
        scc_vec_init(enumerators);
        scc_vec_push(enumerators, &red);
        scc_vec_push(enumerators, &green);
        scc_vec_push(enumerators, &blue);

        scc_ast_decl_t enum_decl;
        scc_ast_decl_enum_init(&enum_decl, nullptr, &enumerators,
                               scc_pos_create());

        scc_ast_type_enum_init(&enum_type, "E", &enum_decl, scc_pos_create());
        SCC_CHECK_AST(&enum_type.base, "enum E { RED, GREEN, BLUE, }",
                      scc_parse_type_name);
    }
}

static void test_specifier_type(void) {
    TEST_CASE("const/volatile on builtin types");
    {
        // const int
        scc_ast_type_t const_int = int_type;
        const_int.quals.is_const = true;
        SCC_CHECK_AST(&const_int.base, "const int", scc_parse_type_name);

        // volatile int
        scc_ast_type_t volatile_int = int_type;
        volatile_int.quals.is_volatile = true;
        SCC_CHECK_AST(&volatile_int.base, "volatile int", scc_parse_type_name);

        // const volatile int
        scc_ast_type_t const_volatile_int = int_type;
        const_volatile_int.quals.is_const = true;
        const_volatile_int.quals.is_volatile = true;
        SCC_CHECK_AST(&const_volatile_int.base, "const volatile int",
                      scc_parse_type_name);
    }

    TEST_CASE("const/volatile on pointers");
    {
        // int * const   (const pointer to int)
        scc_ast_type_t const_ptr_to_int = pointer_int_type;
        const_ptr_to_int.quals.is_const = true;
        SCC_CHECK_AST(&const_ptr_to_int.base, "int * const",
                      scc_parse_type_name);

        // const int *   (pointer to const int)
        scc_ast_type_t const_int = int_type;
        const_int.quals.is_const = true;
        scc_ast_type_t ptr_to_const_int;
        scc_ast_type_pointer_init(&ptr_to_const_int, &const_int,
                                  scc_pos_create());
        SCC_CHECK_AST(&ptr_to_const_int.base, "const int *",
                      scc_parse_type_name);

        // const int * const   (const pointer to const int)
        scc_ast_type_t const_ptr_to_const_int;
        scc_ast_type_pointer_init(&const_ptr_to_const_int, &const_int,
                                  scc_pos_create());
        const_ptr_to_const_int.quals.is_const = true;
        SCC_CHECK_AST(&const_ptr_to_const_int.base, "const int * const",
                      scc_parse_type_name);

        // volatile int * restrict   (restrict pointer to volatile int)
        scc_ast_type_t volatile_int = int_type;
        volatile_int.quals.is_volatile = true;
        scc_ast_type_t restrict_ptr_to_volatile_int;
        scc_ast_type_pointer_init(&restrict_ptr_to_volatile_int, &volatile_int,
                                  scc_pos_create());
        restrict_ptr_to_volatile_int.quals.is_restrict = true;
        SCC_CHECK_AST(&restrict_ptr_to_volatile_int.base,
                      "volatile int * restrict", scc_parse_type_name);
    }

    TEST_CASE("const on array element type");
    {
        // const int [5]
        scc_ast_expr_t size_5;
        scc_ast_expr_literal_int_init(&size_5, "5", false, scc_pos_create());

        scc_ast_type_t const_int = int_type;
        const_int.quals.is_const = true;

        scc_ast_type_t const_array;
        scc_ast_type_array_init(&const_array, &const_int, &size_5,
                                scc_pos_create());
        SCC_CHECK_AST(&const_array.base, "const int [5]", scc_parse_type_name);
    }
}

static void test_hard_type(void) {
    TEST_CASE("pointer to array of pointers to function");
    // int (*(*)[5])(void)
    {
        // 1) 函数类型 int (void)
        scc_ast_decl_t void_param;
        scc_ast_decl_param_init(&void_param, &void_type, nullptr, 0,
                                scc_pos_create());
        scc_ast_decl_vec_t params;
        scc_vec_init(params);
        scc_vec_push(params, &void_param);

        scc_ast_type_t func_type;
        scc_ast_type_function_init(&func_type, &int_type, &params,
                                   scc_pos_create());

        // 2) 指向函数的指针
        scc_ast_type_t ptr_to_func;
        scc_ast_type_pointer_init(&ptr_to_func, &func_type, scc_pos_create());

        // 3) 数组，元素为上述指针，大小5
        scc_ast_expr_t size_5;
        scc_ast_expr_literal_int_init(&size_5, "5", false, scc_pos_create());

        scc_ast_type_t array_of_ptr;
        scc_ast_type_array_init(&array_of_ptr, &ptr_to_func, &size_5,
                                scc_pos_create());

        // 4) 指向数组的指针
        scc_ast_type_t ptr_to_array;
        scc_ast_type_pointer_init(&ptr_to_array, &array_of_ptr,
                                  scc_pos_create());

        SCC_CHECK_AST(&ptr_to_array.base, "int (*(*)[5])(void)",
                      scc_parse_type_name);
    }

    TEST_CASE("pointer to function returning pointer to array");
    // int (*(*)(void))[5]
    {
        // 1) 数组类型 int [5]
        scc_ast_expr_t size_5;
        scc_ast_expr_literal_int_init(&size_5, "5", false, scc_pos_create());

        scc_ast_type_t array_type;
        scc_ast_type_array_init(&array_type, &int_type, &size_5,
                                scc_pos_create());

        // 2) 指向数组的指针
        scc_ast_type_t ptr_to_array;
        scc_ast_type_pointer_init(&ptr_to_array, &array_type, scc_pos_create());

        // 3) 函数类型，返回上述指针，无参数
        scc_ast_decl_t void_param;
        scc_ast_decl_param_init(&void_param, &void_type, nullptr, 0,
                                scc_pos_create());
        scc_ast_decl_vec_t params;
        scc_vec_init(params);
        scc_vec_push(params, &void_param);

        scc_ast_type_t func_type;
        scc_ast_type_function_init(&func_type, &ptr_to_array, &params,
                                   scc_pos_create());

        // 4) 指向函数的指针
        scc_ast_type_t ptr_to_func;
        scc_ast_type_pointer_init(&ptr_to_func, &func_type, scc_pos_create());

        SCC_CHECK_AST(&ptr_to_func.base, "int (*(*)(void))[5]",
                      scc_parse_type_name);
    }

    TEST_CASE("function returning pointer to function");
    // int (*())(void)
    {
        // 1) 函数类型 int (void)
        scc_ast_decl_t void_param;
        scc_ast_decl_param_init(&void_param, &void_type, nullptr, 0,
                                scc_pos_create());
        scc_ast_decl_vec_t params;
        scc_vec_init(params);
        scc_vec_push(params, &void_param);

        scc_ast_type_t func_type;
        scc_ast_type_function_init(&func_type, &int_type, &params,
                                   scc_pos_create());

        // 2) 指向该函数的指针
        scc_ast_type_t ptr_to_func;
        scc_ast_type_pointer_init(&ptr_to_func, &func_type, scc_pos_create());

        // 3) 外部函数类型，返回上述指针，无参数
        scc_ast_type_t outer_func;
        scc_ast_type_function_init(&outer_func, &ptr_to_func, nullptr,
                                   scc_pos_create());

        SCC_CHECK_AST(&outer_func.base, "int (*())(void)", scc_parse_type_name);
    }
}

TEST_LIST = {
    {"test_builtin_type", test_builtin_type},
    {"test_pointer_type", test_pointer_type},
    {"test_array_type", test_array_type},
    {"test_function_type", test_function_type},
    {"test_struct_union_type", test_struct_union_type},
    {"test_enum_type", test_enum_type},
    {"test_specifier_type", test_specifier_type},
    {"test_hard_type", test_hard_type},
    {nullptr, nullptr},
};
