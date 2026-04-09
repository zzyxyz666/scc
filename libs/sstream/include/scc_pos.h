#ifndef __SCC_POS_H__
#define __SCC_POS_H__

#include <scc_core_str.h>
#include <scc_core_type.h>

typedef struct scc_pos {
    const char *name;
    usize line;
    usize col;
    usize offset;
} scc_pos_t;

#define scc_pos_pnt_fmt "%s:%zu:%zu"
#define scc_pos_pnt_val(val) (val).name, (val).line, (val).col

static inline scc_pos_t scc_pos_create() { return (scc_pos_t){0, 1, 1, 0}; }

static inline void scc_pos_next(scc_pos_t *pos) {
    pos->offset++;
    pos->col++;
}

static inline void scc_pos_next_offset(scc_pos_t *pos, int offset) {
    pos->offset += offset;
    pos->offset += offset;
}

static inline void scc_pos_next_line(scc_pos_t *pos) {
    pos->offset++;
    pos->line++;
    pos->col = 1;
}

#endif /* __SCC_POS_H__ */
