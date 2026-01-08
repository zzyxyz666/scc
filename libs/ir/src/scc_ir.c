#include <scc_ir.h>

void scc_ir_type_init(scc_ir_type_t *in, scc_ir_type_tag_t tag) {
    Assert(in != null);
    in->tag = tag;
    switch (tag) {
    case SCC_IR_TYPE_ARRAY:
        in->data.array.base = null;
        in->data.array.len = 0;
        break;
    case SCC_IR_TYPE_PTR:
        in->data.pointer.base = null;
        break;
    case SCC_IR_TYPE_FUNC:
        scc_vec_init(in->data.function.params);
        in->data.function.ret_type = null;
        break;
    case SCC_IR_TYPE_VOID:
    case SCC_IR_TYPE_I32:
        break;
    default:
        UNREACHABLE();
        break;
    }
}

void scc_ir_bblock_init(scc_ir_bblock_t *in, const char *label) {
    Assert(in != null);
    Assert(label != null);
    in->label = label;
    scc_vec_init(in->instrs);
}

void scc_ir_func_init(scc_ir_func_t *in, const char *name) {
    Assert(in != null);
    Assert(name != null);
    in->name = name;
    in->type = null;
    scc_vec_init(in->bblocks);
    scc_vec_init(in->params);
}

void scc_ir_node_init(scc_ir_node_t *in, const char *name,
                      scc_ir_node_tag_t tag) {
    Assert(in != null);
    in->name = name;
    in->tag = tag;
    scc_vec_init(in->used_by);
    in->type = null;

    switch (tag) {
    case SCC_IR_NODE_NULL:
        break;
    case SCC_IR_NODE_CONST_INT:
        // TODO
        in->data.const_int.int32 = 0;
        break;
    case SCC_IR_NODE_ALLOC:
        TODO();
        break;
    case SCC_IR_NODE_LOAD:
        in->data.load.target = null;
        break;
    case SCC_IR_NODE_STORE:
        in->data.store.target = null;
        in->data.store.value = null;
        break;
    case SCC_IR_NODE_GET_PTR:
        in->data.get_ptr.src_addr = null;
        in->data.get_ptr.index = null;
        break;
    case SCC_IR_NODE_OP:
        in->data.op.op = IR_OP_EMPTY;
        in->data.op.lhs = null;
        in->data.op.rhs = null;
        break;
    case SCC_IR_NODE_BRANCH:
        in->data.branch.cond = null;
        in->data.branch.true_bblock = null;
        in->data.branch.false_bblock = null;
        break;
    case SCC_IR_NODE_JUMP:
        in->data.jump.target_bblock = null;
        break;
    case SCC_IR_NODE_CALL:
        scc_vec_init(in->data.call.args);
        in->data.call.callee = null;
        break;
    case SCC_IR_NODE_RET:
        in->data.ret.ret_val = null;
        break;
    default:
        UNREACHABLE();
        break;
    }
}

void scc_ir_cprog_init(ir_cprog_t *in) {
    Assert(in != null);
    scc_vec_init(in->extern_funcs);
    scc_vec_init(in->funcs);
    scc_vec_init(in->global_vals);
}

scc_ir_type_t *scc_ir_type_alloc(scc_ir_type_tag_t tag) {
    scc_ir_type_t *ret = scc_malloc(sizeof(scc_ir_type_t));
    Assert(ret != null);
    scc_ir_type_init(ret, tag);
    return ret;
}
scc_ir_bblock_t *scc_ir_bblock_alloc(const char *label) {
    scc_ir_bblock_t *ret = scc_malloc(sizeof(scc_ir_bblock_t));
    Assert(ret != null);
    scc_ir_bblock_init(ret, label);
    return ret;
}
scc_ir_func_t *scc_ir_func_alloc(const char *name) {
    scc_ir_func_t *ret = scc_malloc(sizeof(scc_ir_func_t));
    Assert(ret != null);
    scc_ir_func_init(ret, name);
    return ret;
}
scc_ir_node_t *scc_ir_node_alloc(const char *name, scc_ir_node_tag_t tag) {
    scc_ir_node_t *ret = scc_malloc(sizeof(scc_ir_node_t));
    Assert(ret != null);
    scc_ir_node_init(ret, name, tag);
    return ret;
}
