#ifndef __SCC_PARSE_TYPE_H__
#define __SCC_PARSE_TYPE_H__

#include <scc_ast.h>
#include <scc_ast_utils.h>

static inline void scc_ast_type_pointer_init(scc_ast_qual_type_t *type,
                                             scc_ast_canon_type_t *canon,
                                             scc_ast_qual_type_t *pointee,
                                             scc_pos_t loc) {
    Assert(type != nullptr && pointee != nullptr);
    type->base.loc = loc;
    type->base.type = SCC_AST_TYPE_POINTER;
    type->quals = (scc_ast_decl_specifier_t){0};
    type->type = canon;
    canon->pointer.pointee = pointee;
}

// size can be nullptr
static inline void scc_ast_type_array_init(scc_ast_qual_type_t *type,
                                           scc_ast_canon_type_t *canon,
                                           scc_ast_qual_type_t *element,
                                           scc_ast_expr_t *size,
                                           scc_pos_t loc) {
    Assert(type != nullptr && element != nullptr);
    type->base.loc = loc;
    type->base.type = SCC_AST_TYPE_ARRAY;
    type->quals = (scc_ast_decl_specifier_t){0};
    type->type = canon;
    canon->array.element = element;
    canon->array.size = size;
}

// return_type and params can be nullptr
static inline void scc_ast_type_function_init(scc_ast_qual_type_t *type,
                                              scc_ast_canon_type_t *canon,
                                              scc_ast_qual_type_t *return_type,
                                              scc_ast_decl_vec_t *params,
                                              scc_pos_t loc) {
    Assert(type != nullptr);
    type->base.loc = loc;
    type->base.type = SCC_AST_TYPE_FUNCTION;
    type->quals = (scc_ast_decl_specifier_t){0};
    type->type = canon;
    canon->function.return_type = return_type;
    if (params == nullptr) {
        scc_vec_init(canon->function.params);
    } else {
        canon->function.params = *params;
        scc_vec_init(*params);
    }
}

static inline void _scc_ast_type_record_init(scc_ast_qual_type_t *type,
                                             scc_ast_canon_type_t *canon,
                                             scc_ast_node_kind_t type_kind,
                                             const char *name,
                                             scc_ast_decl_t *decl,
                                             scc_pos_t loc) {
    Assert(type != nullptr);
    type->base.loc = loc;
    type->base.type = type_kind;
    type->quals = (scc_ast_decl_specifier_t){0};
    type->type = canon;
    canon->record.name = name;
    canon->record.decl = decl;
}

// name and decl can be nullptr
static inline void scc_ast_type_struct_init(scc_ast_qual_type_t *type,
                                            scc_ast_canon_type_t *canon,
                                            const char *name,
                                            scc_ast_decl_t *decl,
                                            scc_pos_t loc) {
    _scc_ast_type_record_init(type, canon, SCC_AST_TYPE_STRUCT, name, decl,
                              loc);
}

// name and decl can be nullptr
static inline void
scc_ast_type_union_init(scc_ast_qual_type_t *type, scc_ast_canon_type_t *canon,
                        const char *name, scc_ast_decl_t *decl, scc_pos_t loc) {
    _scc_ast_type_record_init(type, canon, SCC_AST_TYPE_UNION, name, decl, loc);
}

// name and decl can be nullptr
static inline void scc_ast_type_enum_init(scc_ast_qual_type_t *type,
                                          scc_ast_canon_type_t *canon,
                                          const char *name,
                                          scc_ast_decl_t *decl, scc_pos_t loc) {
    _scc_ast_type_record_init(type, canon, SCC_AST_TYPE_ENUM, name, decl, loc);
}

static inline void scc_ast_type_typedef_init(scc_ast_qual_type_t *type,
                                             scc_ast_canon_type_t *canon,
                                             const char *name,
                                             scc_ast_decl_t *target,
                                             scc_pos_t loc) {
    Assert(type != nullptr && target != nullptr);
    type->base.loc = loc;
    type->base.type = SCC_AST_TYPE_TYPEDEF;
    type->quals = (scc_ast_decl_specifier_t){0};
    type->type = canon;
    canon->typedef_type.name = name;
    canon->typedef_type.decl = target;
}

#endif /* __SCC_PARSE_TYPE_H__ */
