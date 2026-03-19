#ifndef __SCC_FORMAT_LINKER_H__
#define __SCC_FORMAT_LINKER_H__

#include "sccf_builder.h"

typedef SCC_VEC(sccf_t) sccf_vec_t;

typedef struct {
    sccf_builder_t builder;

    sccf_vec_t link_sccfs;
    scc_strpool_t strpool;
    scc_hashtable_t str2offset;
    sccf_sym_vec_t symtab;
    sccf_reloc_vec_t relocs;
} sccf_linker_t;

#endif /* __SCC_FORMAT_LINKER_H__ */
