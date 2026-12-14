/* Process module used by the userspace-interrupt ABI test.
 *
 * The parent forks through a real syscall and records the child pid.  The
 * cloned child is resumed by the kernel, starts the real timer device through
 * a syscall, and performs repeated work and syscalls while timer interrupts are
 * delivered from process context.
 */
#include <stdint.h>

#define TEST_CLONE_SYSCALL 80
#define TEST_START_TIMER_SYSCALL 81
#define TEST_TIMER_COUNT_SYSCALL 82
#define TEST_FINISH_SYSCALL 83

#define TARGET_IRQS 3

#define PARENT_MARKER_ADDR 0x2000u
#define PARENT_CHILD_PID_ADDR 0x2004u
#define PARENT_GUARD_ADDR 0x2008u

#define CHILD_MARKER_ADDR 0x2020u
#define CHILD_COUNT_ADDR 0x2024u
#define CHILD_GUARD_ADDR 0x2028u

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

__attribute__((noinline)) static void spin_once(volatile uint32_t* state) {
    *state = *state * 1664525u + 1013904223u;
}

void _start(void) __attribute__((export_name("_start")));
void _start(void) {
    volatile uint32_t guard0 = GUARD0;
    volatile uint32_t guard1 = GUARD1;
    volatile uint32_t stack_value = STACK_GUARD;
    const uint32_t guards_before = guard0 ^ guard1;

    const int child_pid = wasp_sys_call(TEST_CLONE_SYSCALL, 0, 0, 0, 0, 0, 0);

    if (child_pid != 0) {
        *(volatile uint32_t*)PARENT_MARKER_ADDR = PARENT_MARKER;
        *(volatile uint32_t*)PARENT_CHILD_PID_ADDR = (uint32_t)child_pid;
        *(volatile uint32_t*)PARENT_GUARD_ADDR =
            guard_check(guards_before, guard0, guard1, stack_value);
        return;
    }

    const int start_result =
        wasp_sys_call(TEST_START_TIMER_SYSCALL, 0, 0, 0, 0, 0, 0);

    int count = 0;
    if (start_result == 0) {
        volatile uint32_t state = 0x13579BDFu;
        for (int attempt = 0; attempt < 100; attempt++) {
            for (uint32_t i = 0; i < 200000u; i++)
                spin_once(&state);

            count = wasp_sys_call(TEST_TIMER_COUNT_SYSCALL, 0, 0, 0, 0, 0, 0);
            if (count >= TARGET_IRQS)
                break;
        }
    }

    const int finish_result =
        wasp_sys_call(TEST_FINISH_SYSCALL, 0, 0, 0, 0, 0, 0);
    if (finish_result > count)
        count = finish_result;

    *(volatile uint32_t*)CHILD_MARKER_ADDR = CHILD_MARKER;
    *(volatile uint32_t*)CHILD_COUNT_ADDR =
        start_result == 0 ? (uint32_t)count : 0xFFFFFFFFu;
    *(volatile uint32_t*)CHILD_GUARD_ADDR =
        guard_check(guards_before, guard0, guard1, stack_value);
}
