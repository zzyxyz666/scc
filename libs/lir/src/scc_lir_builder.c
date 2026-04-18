#include <scc_lir_builder.h>
#include <scc_lir_module.h>

void scc_lir_builder_init(scc_lir_builder_t *builder,
                          scc_lir_module_t *module) {
    Assert(module != nullptr);
    builder->cur_bb = nullptr;
    builder->func = nullptr;
    builder->module = module;
    scc_hashtable_usize_init(&builder->value_to_vreg);
}

void scc_lir_builder_drop(scc_lir_builder_t *builder) {
    scc_hashtable_drop(&builder->value_to_vreg);
}

void scc_lir_builder_begin_func(scc_lir_builder_t *builder, const char *name) {
    Assert(builder != nullptr);
    scc_lir_func_t *func = scc_malloc(sizeof(scc_lir_func_t));
    builder->func = func;
    Assert(builder->func != nullptr);
    builder->cur_bb = nullptr;

    // Init;
    func->next_bb_uid = 1;
    func->vregs_count = 0;
    func->name = nullptr;
    func->frame_size = 0;
    func->attr = 0;
    func->name = name;
    scc_vec_init(func->bblocks);
    scc_hashtable_usize_init(&func->bb_map);
}

void scc_lir_builder_end_func(scc_lir_builder_t *builder) {
    Assert(builder != nullptr && builder->module != nullptr);
    scc_lir_module_add_func_def(builder->module, builder->func);
    builder->func = nullptr;
}

void scc_lir_builder_begin_bblock(scc_lir_builder_t *builder,
                                  const char *label) {
    Assert(builder != nullptr && builder->module != nullptr &&
           builder->func != nullptr);
    Assert(builder->cur_bb == nullptr);
    scc_vec_push(builder->func->bblocks, (scc_lir_bblock_t){0});
    builder->cur_bb = &scc_vec_at(builder->func->bblocks,
                                  scc_vec_size(builder->func->bblocks) - 1);

    builder->cur_bb->id = builder->func->next_bb_uid++;
    scc_vec_init(builder->cur_bb->ins);
    builder->cur_bb->label = label;
}

void scc_lir_builder_end_bblock(scc_lir_builder_t *builder) {
    builder->cur_bb = nullptr;
}

void scc_lir_builder_add_instr(scc_lir_builder_t *builder,
                               const scc_lir_instr_t *instr) {
    Assert(builder != nullptr && builder->cur_bb != nullptr &&
           instr != nullptr);
    scc_vec_push(builder->cur_bb->ins, *instr);
}

unsigned int scc_lir_builder_new_vreg(scc_lir_builder_t *builder) {
    return builder->func->vregs_count++;
}
