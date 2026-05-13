#ifndef __SCC_FRAME_LAYOUT_H__
#define __SCC_FRAME_LAYOUT_H__

#include "../scc_mir_module.h"

struct scc_frame_layout;
typedef struct scc_frame_layout scc_frame_layout_t;
typedef void (*scc_frame_layout_impl_fn)(scc_frame_layout_t *ctx,
                                         scc_mir_module_t *mir_module,
                                         scc_mir_func_t *mir_func);

struct scc_frame_layout {
    scc_frame_layout_impl_fn impl_fn;
    int offset;
};

#endif /* __SCC_FRAME_LAYOUT_H__ */
