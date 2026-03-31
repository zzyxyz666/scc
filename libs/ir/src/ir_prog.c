#include <ir_prog.h>

void scc_ir_cprog_init(scc_ir_cprog_t *in) {
    scc_vec_init(in->func_decls);
    scc_vec_init(in->func_defs);
    scc_vec_init(in->global_vals);
    scc_ir_module_init(&in->module);
}

void scc_ir_cprog_drop(scc_ir_cprog_t *in) {
    scc_vec_free(in->func_decls);
    scc_vec_free(in->func_defs);
    scc_vec_free(in->global_vals);
    scc_ir_module_drop(&in->module);
}
