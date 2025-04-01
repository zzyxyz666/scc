#ifndef __SMCC_ASM_H__
#define __SMCC_ASM_H__
// typedef unsigned long long rt_size_t;
// extern void* _syscall_fopen  (const char* path);
// extern int   _syscall_fread  (void* handle, char* buf, rt_size_t size);
// extern int   _syscall_fwrite (void* handle, const char* buf, rt_size_t size);
// extern void  _syscall_fseek  (void* handle, long offset);


#include <lib/core.h>

#include "riscv32/riscv32_asm.h"
#include "riscv32/riscv32_asm.h"
typedef union asm_prog {
    rv32_prog_t rv32;
} asm_prog_t;

#endif
