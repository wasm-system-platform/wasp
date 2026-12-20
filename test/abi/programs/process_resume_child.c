/* Process module used by the process-resumption ABI test.
 *
 * The parent forks twice through a real sys.call.  Each cloned child resumes
 * with result 0 through process.resume, while the parent continues with the
 * returned child pid.  All three paths record their return value and verify
 * that locals and stack memory survived the switches.
 */

#include <stdint.h>

#define TEST_CLONE_SYSCALL 77

#define PARENT_MARKER_ADDR 0x2000u
#define PARENT_RESULT0_ADDR 0x2004u
#define PARENT_RESULT1_ADDR 0x2008u
#define PARENT_GUARD0_ADDR 0x200Cu
#define PARENT_GUARD1_ADDR 0x2010u

#define CHILD1_MARKER_ADDR 0x2020u
#define CHILD1_RESULT_ADDR 0x2024u
#define CHILD1_GUARD_ADDR 0x2028u

#define CHILD2_MARKER_ADDR 0x2030u
#define CHILD2_RESULT_ADDR 0x2034u
#define CHILD2_GUARD_ADDR 0x2038u

#define PARENT_MARKER 0x50415245u
#define CHILD_MARKER 0x4348494Cu

#define GUARD0 0x11223344u
#define GUARD1 0x55667788u
#define STACK_GUARD 0xCAFEBABEu

int wasp_sys_call(int nr, int a0, int a1, int a2, int a3, int a4, int a5)
    __attribute__((import_module("sys"), import_name("call")));

static uint32_t guard_check(uint32_t guards_before, uint32_t guard0,
                            uint32_t guard1, uint32_t stack_value) {
    return (guards_before ^ guard0 ^ guard1) |
           (stack_value == STACK_GUARD ? 0u : 1u);
}

void _start(void) __attribute__((export_name("_start")));
void _start(void) {
    volatile uint32_t guard0 = GUARD0;
    volatile uint32_t guard1 = GUARD1;
    volatile uint32_t stack_value = STACK_GUARD;
    const uint32_t guards_before = guard0 ^ guard1;

    const int r1 = wasp_sys_call(TEST_CLONE_SYSCALL, 0, 0, 0, 0, 0, 0);

    if (r1 == 0) {
        *(volatile uint32_t*)CHILD1_MARKER_ADDR = CHILD_MARKER;
        *(volatile uint32_t*)CHILD1_RESULT_ADDR = (uint32_t)r1;
        *(volatile uint32_t*)CHILD1_GUARD_ADDR =
            guard_check(guards_before, guard0, guard1, stack_value);
        return;
    }

    *(volatile uint32_t*)PARENT_RESULT0_ADDR = (uint32_t)r1;
    *(volatile uint32_t*)PARENT_GUARD0_ADDR =
        guard_check(guards_before, guard0, guard1, stack_value);

    const int r2 = wasp_sys_call(TEST_CLONE_SYSCALL, 0, 0, 0, 0, 0, 0);

    if (r2 == 0) {
        *(volatile uint32_t*)CHILD2_MARKER_ADDR = CHILD_MARKER;
        *(volatile uint32_t*)CHILD2_RESULT_ADDR = (uint32_t)r2;
        *(volatile uint32_t*)CHILD2_GUARD_ADDR =
            guard_check(guards_before, guard0, guard1, stack_value);
        return;
    }

    *(volatile uint32_t*)PARENT_RESULT1_ADDR = (uint32_t)r2;
    *(volatile uint32_t*)PARENT_GUARD1_ADDR =
        guard_check(guards_before, guard0, guard1, stack_value);
    *(volatile uint32_t*)PARENT_MARKER_ADDR = PARENT_MARKER;
}
