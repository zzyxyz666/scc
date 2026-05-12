#ifndef __SCC_FRAME_LAYOUT_H__
#define __SCC_FRAME_LAYOUT_H__

#include "../scc_mir_module.h"

typedef struct scc_frame_layout {
    scc_mir_func_t *func;
} scc_frame_layout_t;

void scc_frame_layout(scc_frame_layout_t *ctx, scc_mir_module_t *module);

#endif /* __SCC_FRAME_LAYOUT_H__ */
