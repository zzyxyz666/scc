#include <scc_ir2mcode_log.h>

#include <scc_ir2sccf.h>

static inline void scc_ir_sym_to_sccf_sym(const scc_cfg_symbol_t *symbol,
                                          sccf_sym_t *sym) {
    switch (symbol->kind) {
    case SCC_CFG_SYMBOL_KIND_DATA:
        sym->sccf_sym_type = SCCF_SYM_TYPE_DATA;
        sym->sccf_sect_type = SCCF_SECT_DATA;
        break;
    case SCC_CFG_SYMBOL_KIND_FUNC:
        sym->sccf_sym_type = SCCF_SYM_TYPE_FUNC;
        sym->sccf_sect_type = SCCF_SECT_CODE;
        break;
    case SCC_CFG_SYMBOL_KIND_EXTERN:
        sym->sccf_sym_type = SCCF_SYM_TYPE_EXTERN;
        sym->sccf_sect_type = SCCF_SECT_NONE;
        break;
    }

    switch (symbol->linkage) {
    case SCC_CFG_SYMBOL_LINK_GLOABL:
        sym->sccf_sym_bind = SCCF_SYM_BIND_GLOBAL;
        break;
    case SCC_CFG_SYMBOL_LINK_LOCAL:
        sym->sccf_sym_bind = SCCF_SYM_BIND_LOCAL;
        break;
    default:
        break;
    }
}

static inline void scc_ir_symbol_to_sect_data(const scc_cfg_symbol_t *symbol,
                                              sccf_sect_data_t *sect_data) {
    if (symbol->kind != SCC_CFG_SYMBOL_KIND_DATA) {
        return;
    }
    scc_mir_symbol_meta_t *meta = SCC_MIR_SYMBOL_META(symbol);
    for (usize i = 0; i < meta->data.size; i += 1) {
        scc_vec_push(*sect_data, meta->data.init_data[i]);
    }
    // struct {
    //     u8 *init_data; // 初始化数据（若为 nullptr 则零初始化）
    //     usize size;    // 数据大小（字节）
    //     int align;     // 对齐要求
    // } data;
}

static void emit_mir_module(sccf_builder_t *builder, scc_mcode_t *mcode,
                            scc_mir_module_t *mir_module) {
    LOG_DEBUG("emit MIR to SCCF (%zu funcs)",
              scc_vec_size(mir_module->cfg_module.funcs));

    scc_hashtable_t bblock_offset;

    scc_vec_foreach(mir_module->cfg_module.funcs, i) {
        if (i == 0)
            continue;
        scc_mir_func_t *func = &scc_vec_at(mir_module->cfg_module.funcs, i);
        LOG_DEBUG("  emit func[%zu] '%s'", (size_t)i,
                  func->name ? func->name : "?");

        sccf_sym_t *sym = sccf_builder_get_symbol_unsafe(builder, func->name);
        Assert(sym != nullptr);
        sym->sccf_sect_offset = scc_mcode_size(mcode);

        scc_hashtable_usize_init(&bblock_offset);
        scc_reloc_vec_t relocs;
        scc_vec_init(relocs);
        scc_vec_foreach(func->bblocks, j) {
            scc_cfg_bblock_id_t id = scc_vec_at(func->bblocks, j);
            const scc_cfg_bblock_t *bb =
                scc_cfg_module_unsafe_get_bblock(&mir_module->cfg_module, id);

            // 插入bblock的offset
            scc_hashtable_set(&bblock_offset, (void *)(usize)id,
                              (void *)scc_mcode_size(mcode));

            scc_mir_instr_vec_t *instrs = SCC_MIR_BBLOCK_VALUES_PTR(bb);
            scc_vec_foreach(*instrs, k) {
                const scc_mir_instr_t *ins =
                    scc_vec_sized_at_ptr(*instrs, mir_module->instr_size, k);
                // FIXME reloc symbol needed
                scc_ir2mcode_emit_instr(mcode, &relocs, ins);
            }
        }

        scc_vec_foreach(relocs, j) {
            scc_reloc_t *reloc = &scc_vec_at(relocs, j);
            if (reloc->target_kind == SCC_RELOC_TARGET_BBLOCK) {
                reloc->target_kind = SCC_RELOC_TARGET_NONE;
                usize addr = (usize)scc_hashtable_get(
                    &bblock_offset, (void *)(usize)reloc->bblock_id);
                Assert(addr != 0);
                scc_ir2mcode_patch(mcode, reloc, addr);
            } else if (reloc->target_kind == SCC_RELOC_TARGET_SYMBOL) {
                usize sym_idx =
                    sccf_builder_get_symbol_idx(builder, reloc->symbol);
                Assert(sym_idx != 0);
                sccf_builder_add_reloc(builder,
                                       (sccf_reloc_t){
                                           .addend = reloc->addend,
                                           .offset = reloc->offset,
                                           .reloc_type = reloc->arch_type,
                                           .sect_type = SCCF_SECT_CODE,
                                           .sym_idx = sym_idx,
                                       });
            } else {
                TODO();
            }
        }
        scc_vec_free(relocs);
        // 重定向bblock的reloc
        scc_hashtable_drop(&bblock_offset);
    }
}

void scc_ir2sccf(sccf_builder_t *builder, scc_mir_module_t *mir_module) {
    LOG_INFO("MIR -> SCCF conversion (%zu symbols, %zu funcs)",
             scc_vec_size(mir_module->cfg_module.symbols),
             scc_vec_size(mir_module->cfg_module.funcs));
    sccf_builder_init(builder);
    sccf_sect_data_t sect_data;
    scc_vec_init(sect_data);

    scc_vec_foreach(mir_module->cfg_module.symbols, i) {
        if (i == 0) {
            // FIXME
            continue;
        }

        scc_cfg_symbol_t *symbol =
            &scc_vec_at(mir_module->cfg_module.symbols, i);

        if (symbol->name == nullptr) {
            LOG_ERROR("Symbol name is null");
            continue;
        }

        sccf_sym_t sym = {0};
        scc_ir_sym_to_sccf_sym(symbol, &sym);

        // FIXME 区分只读
        if (sym.sccf_sect_type == SCCF_SECT_DATA ||
            sym.sccf_sect_type == SCCF_SECT_RODATA) {
            sym.sccf_sect_offset = scc_vec_size(sect_data);
            scc_ir_symbol_to_sect_data(symbol, &sect_data);
            sym.sccf_sym_size = scc_vec_size(sect_data) - sym.sccf_sect_offset;
        }

        usize sym_idx = sccf_builder_add_symbol(builder, symbol->name, &sym);
        Assert(sym_idx != 0);
    }

    sccf_sect_data_t sect_code = {0};
    scc_vec_init(sect_code);
    scc_mcode_t mcode = {0};
    // TODO choice arch
    scc_mcode_init(&mcode, SCC_MCODE_ARCH_X86_64);
    emit_mir_module(builder, &mcode, mir_module);
    scc_vec_unsafe_from_buffer(sect_code, (u8 *)scc_mcode_unsafe_data(&mcode),
                               scc_mcode_size(&mcode));

    scc_vec_foreach(builder->relocs, i) {
        sccf_reloc_t *reloc = &scc_vec_at(builder->relocs, i);
        if (reloc->sym_idx == 0) {
            Panic("relocate to an invalid symbol");
        }
        sccf_sym_t *sym = &scc_vec_at(builder->symtab, reloc->sym_idx);
        if (sym->sccf_sym_type != SCCF_SYM_TYPE_EXTERN) {

            if (sym->sccf_sect_type == SCCF_SECT_CODE &&
                sym->sccf_sym_type == SCCF_SYM_TYPE_FUNC) {
                i64 target_off = sym->sccf_sect_offset;

                scc_ir2mcode_patch(&mcode,
                                   &(scc_reloc_t){
                                       .target_kind = SCC_RELOC_TARGET_SYMBOL,
                                       .arch_type = reloc->reloc_type,
                                       .offset = reloc->offset,
                                       .addend = reloc->addend,
                                   },
                                   target_off);
                reloc->reloc_type = SCCF_RELOC_TYPE_EMPTY;
            }
        }
    }

    sccf_builder_add_text_section(builder, &sect_code);
    sccf_builder_add_data_section(builder, &sect_data);
}
