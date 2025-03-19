#ifndef __SMCC_RT_H__
#define __SMCC_RT_H__

#include "std/rt_api_def.h"
#include "std/rt_type.h"
#include "log/log.h"
#include "rt_alloc.h"
#include "rt_string.h"

void init_rt();

// define
#define _SMCC_STR(str) #str
#define SMCC_STR(str) _SMCC_STR(str)

#define SMCC_ARRLEN(arr) (sizeof(arr) / sizeof(arr[0]))

#endif // __SMCC_RT_H__
