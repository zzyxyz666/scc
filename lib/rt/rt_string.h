#ifndef __SMCC_RT_STRING_H__
#define __SMCC_RT_STRING_H__

#include "std/rt_api_def.h"

int rt_memcmp(const void* s1, const void* s2, rt_size_t n);
int rt_strcmp(const char* s1, const char* s2);

void* rt_memcpy(void* restrict dest, const void* restrict src, rt_size_t n);
void* rt_memset(void* s, int c, rt_size_t n);

rt_size_t rt_strlen(const char* s);
u32_t rt_strhash(const char* s);

#endif // __SMCC_RT_STRING_H__
