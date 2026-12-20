/* Child program used by the process-switch/syscall ABI test.
 *
 * It writes an entry marker, preserves guard values across a real sys.call,
 * writes the returned value and a guard-check result into its own linear
 * memory, then returns.  The parent test inspects that memory afterwards.
 */

#include <stdint.h>

#define PROCESS_CHILD_MARKER_ADDR 0x2000u
#define PROCESS_CHILD_RESULT_ADDR 0x2004u
#define PROCESS_CHILD_GUARD_ADDR 0x2008u

#define PROCESS_CHILD_MARKER_VALUE 0xC0DEF00Du
#define PROCESS_CHILD_SYSCALL_RET 0x12345678

#define PROCESS_CHILD_GUARD0 0x11223344u
#define PROCESS_CHILD_GUARD1 0x55667788u

int wasp_sys_call(int nr, int a0, int a1, int a2, int a3, int a4, int a5)
    __attribute__((import_module("sys"), import_name("call")));

void _start(void) __attribute__((export_name("_start")));
void _start(void) {
    volatile uint32_t guard0 = PROCESS_CHILD_GUARD0;
    volatile uint32_t guard1 = PROCESS_CHILD_GUARD1;
    const uint32_t guard_check = guard0 ^ guard1;

    *(volatile uint32_t*)PROCESS_CHILD_MARKER_ADDR = PROCESS_CHILD_MARKER_VALUE;

    const uint32_t result = (uint32_t)wasp_sys_call(42, 11, 22, 33, 44, 55, 66);

    *(volatile uint32_t*)PROCESS_CHILD_RESULT_ADDR = result;
    *(volatile uint32_t*)PROCESS_CHILD_GUARD_ADDR =
        guard_check ^ guard0 ^ guard1;
}
