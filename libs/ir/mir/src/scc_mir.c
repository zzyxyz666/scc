#include "scc_mir.h"

void scc_mir_func_meta_init(scc_mir_func_meta_t *func_meta) {
    func_meta->frame_size = 0;
    func_meta->stack_alignment = 0;
    scc_vec_init(func_meta->stack_slots);
    scc_hashtable_usize_init(&func_meta->vreg2preg);
    scc_hashtable_usize_init(&func_meta->vreg2slot);
}
