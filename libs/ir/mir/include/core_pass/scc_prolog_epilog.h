#ifndef __SCC_PROLOG_EPILOG_H__
#define __SCC_PROLOG_EPILOG_H__

#include "../scc_mir_module.h"
#include <scc_lir_module.h>

typedef void (*scc_prolog_epilog_fn)(void *userdata,
                                     const scc_mir_func_t *func);

typedef struct scc_prolog_epilog {
    scc_prolog_epilog_fn prolog;
    scc_prolog_epilog_fn epilog;
} scc_prolog_epilog_t;

#endif /* __SCC_PROLOG_EPILOG_H__ */
