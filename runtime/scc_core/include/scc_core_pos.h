#ifndef __SCC_CORE_POS_H__
#define __SCC_CORE_POS_H__

#include "scc_core_str.h"
#include "scc_core_type.h"
typedef struct scc_pos {
    scc_cstring_t name;
    usize line;
    usize col;
    usize offset;
} scc_pos_t;

static inline scc_pos_t scc_pos_create() {
    return (scc_pos_t){scc_cstring_create(), 1, 1, 0};
}

static inline void scc_pos_next(scc_pos_t *pos) {
    pos->offset++;
    pos->col++;
}

static inline void scc_pos_next_line(scc_pos_t *pos) {
    pos->offset++;
    pos->line++;
    pos->col = 1;
}

#endif /* __SCC_CORE_POS_H__ */
