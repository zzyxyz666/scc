#include "ccompiler.h"

asm_prog_t* smcc_cc(smcc_cc_t* cc) {
    ast_node_t* root = cc_frontend(cc->file, cc->stream, cc->sread);

    // TODO add config
    ir_prog_t* prog = cc_middleend(root, &cc->midend_conf);

    // TODO add config
    asm_prog_t* asm_prog = cc_backend(prog, &cc->backend_conf);
}
