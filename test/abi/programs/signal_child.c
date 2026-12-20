/* Process module used by the signal delivery ABI test.
 *
 * The process installs a real wasm function pointer as its signal handler by
 * passing it through a syscall, triggers two signals, and verifies that the
 * handler receives the signal number and that execution resumes with locals
 * and stack state intact.
 */
#include <stdint.h>

#define TEST_SIGNAL_SYSCALL 90

#define SIGNAL_COUNT_ADDR 0x2000u
#define SIGNAL_LAST_ADDR 0x2004u
#define SIGNAL_MARKER_ADDR 0x2008u
#define SIGNAL_GUARD_ADDR 0x200Cu
#define SIGNAL_RESUME_ADDR 0x2010u

#define SIGNAL_MARKER 0x5349474Eu

#define GUARD0 0x11223344u
#define GUARD1 0x55667788u
#define STACK_GUARD 0xCAFEBABEu

int wasp_sys_call(int nr, int a0, int a1, int a2, int a3, int a4, int a5)
    __attribute__((import_module("sys"), import_name("call")));

static volatile uint32_t signal_count;
static volatile uint32_t signal_last;

static void table_anchor(int unused) { (void)unused; }
static void (*volatile table_anchor_ptr)(int) = table_anchor;

static __attribute__((noinline)) void signal_handler_helper(int signum) {
    signal_last = (uint32_t)signum;
}

void signal_handler(int signum) __attribute__((export_name("signal_handler")));
void signal_handler(int signum) {
    signal_count++;
    signal_handler_helper(signum);
}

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

    signal_count = 0;
    signal_last = 0;

    /* Keep an indirect table for function-pointer based signal handlers. */
    table_anchor_ptr(0);

    const int handler_idx = (int)(uintptr_t)&signal_handler;

    const int result1 =
        wasp_sys_call(TEST_SIGNAL_SYSCALL, handler_idx, 42, 0, 0, 0, 0);
    const uint32_t count1 = signal_count;
    const uint32_t last1 = signal_last;
    const uint32_t guard1_state =
        guard_check(guards_before, guard0, guard1, stack_value);

    const int result2 =
        wasp_sys_call(TEST_SIGNAL_SYSCALL, handler_idx, 7, 0, 0, 0, 0);
    const uint32_t count2 = signal_count;
    const uint32_t last2 = signal_last;
    const uint32_t guard2_state =
        guard_check(guards_before, guard0, guard1, stack_value);

    const uint32_t guard_state = guard1_state | guard2_state;
    const uint32_t resumed = count1 == 1u && last1 == 42u && result1 == 0 &&
                             count2 == 2u && last2 == 7u && result2 == 0 &&
                             guard_state == 0u;

    *(volatile uint32_t*)SIGNAL_COUNT_ADDR = count2;
    *(volatile uint32_t*)SIGNAL_LAST_ADDR = last2;
    *(volatile uint32_t*)SIGNAL_MARKER_ADDR = SIGNAL_MARKER;
    *(volatile uint32_t*)SIGNAL_GUARD_ADDR = guard_state;
    *(volatile uint32_t*)SIGNAL_RESUME_ADDR = resumed;
}
