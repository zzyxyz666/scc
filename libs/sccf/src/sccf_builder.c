#include <sccf_builder.h>

void sccf_builder_init(sccf_builder_t *builder) {
    builder->aligned = 64;
    sccf_init(&builder->sccf);
    scc_strpool_init(&builder->strpool);
    scc_hashtable_init(&builder->str2offset,
                       (scc_hashtable_hash_func_t)scc_strhash32,
                       (scc_hashtable_equal_func_t)scc_strcmp);
    scc_vec_init(builder->relocs);
    scc_vec_init(builder->syms);
}

void sccf_builder_add_section(sccf_builder_t *builder,
                              sccf_sect_header_t *sect_header,
                              sccf_sect_data_t *sect_data) {
    Assert((usize)(sect_header->size) == scc_vec_size(*sect_data));
    builder->sccf.header.sect_header_num += 1;
    scc_vec_push(builder->sccf.sect_headers, *sect_header);
    scc_vec_push(builder->sccf.sect_datas, *sect_data);
}

void sccf_builder_to_buffer(sccf_builder_t *builder, sccf_buffer_t *buffer) {
    Assert(builder != null && buffer != null);
    // TODO symtab strtab reloc
    // sccf_sect_header_t symtab_header;
    // sccf_sect_data_t symtab_data;
    // sccf_builder_add_section(builder, &symtab_header, &symtab_data);

    sccf_write(&builder->sccf, buffer);
}

void sccf_builder_to_file(sccf_builder_t *builder, const char *file_path) {
    Assert(builder != null && file_path != null);
    scc_file_t fp = scc_fopen(file_path, SCC_FILE_WRITE);
    if (fp == null) {
        LOG_ERROR("file can't open %s", file_path);
        return;
    }
    sccf_buffer_t buffer;
    scc_vec_init(buffer);
    sccf_builder_to_buffer(builder, &buffer);
    usize write_size =
        scc_fwrite(fp, scc_vec_unsafe_get_data(buffer), scc_vec_size(buffer));
    if (write_size != scc_vec_size(buffer)) {
        LOG_ERROR("file write failed expect write %zu but got %zu",
                  scc_vec_size(buffer), write_size);
    }
    scc_vec_free(buffer);
    scc_fclose(fp);
}
