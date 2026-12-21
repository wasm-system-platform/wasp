#pragma once

#include <stdint.h>

/* Minimal WASP userspace syscall ABI shared by dynamic test modules. */
int wasp_sys_call(int nr, int a0, int a1, int a2, int a3, int a4, int a5)
    __attribute__((import_module("sys"), import_name("call")));

#define WASP_SYS_write 64
#define WASP_SYS_mmap2 222

#define WASP_PROT_READ 1
#define WASP_PROT_WRITE 2
#define WASP_MAP_PRIVATE 0x02
#define WASP_MAP_ANONYMOUS 0x20
