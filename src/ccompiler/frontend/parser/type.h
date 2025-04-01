#ifndef __TYPE_H__
#define __TYPE_H__

#include "../lexer/token.h"

typedef enum {
    TYPE_VOID,
    TYPE_CHAR,
    TYPE_SHORT,
    TYPE_INT,
    TYPE_LONG,
    TYPE_LONG_LONG,
    TYPE_FLOAT,
    TYPE_DOUBLE,
    TYPE_LONG_DOUBLE,

    // prefix
    TYPE_SIGNED,
    TYPE_UNSIGNED,
    // TYPE_BOOL,
    // TYPE_COMPLEX,
    // TYPE_IMAGINARY,

    TYPE_ENUM,
    TYPE_ARRAY,
    TYPE_STRUCT,
    TYPE_UNION,
    TYPE_FUNCTION,
    TYPE_POINTER,
    TYPE_ATOMIC,

    TYPE_TYPEDEF,
} data_type_t;

#endif
