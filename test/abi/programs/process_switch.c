/* ABI regression support for process switching and syscall transitions.
 *
 * The kernel module exports a function that starts a previously loaded process
 * through the real process.run import, plus the handlers required by the WASP
 * kernel ABI.  The child process performs a real sys.call and records the
 * result and a guard value in its own memory so the test can verify that it
 * executed and resumed correctly.
 */

#include <stdbool.h>
#include <stdint.h>

#define TEST_SYSCALL_NR 42
#define TEST_SYSCALL_RET 0x12345678
#define TEST_ARG0 11
#define TEST_ARG1 22
#define TEST_ARG2 33
#define TEST_ARG3 44
#define TEST_ARG4 55
#define TEST_ARG5 66

int wasp_process_run(int pid, int execve_stack)
    __attribute__((import_module("process"), import_name("run")));

static volatile int syscall_pid;
static volatile int syscall_nr;
static volatile int syscall_arg0;
static volatile int syscall_arg1;
static volatile int syscall_arg2;
static volatile int syscall_arg3;
static volatile int syscall_arg4;
static volatile int syscall_arg5;
static volatile int syscall_count;

int sys_call_handler(int pid, int nr, int a0, int a1, int a2, int a3, int a4,
                     int a5) __attribute__((export_name("sys_call_handler")));
int sys_call_handler(int pid, int nr, int a0, int a1, int a2, int a3, int a4,
                     int a5) {
    syscall_pid = pid;
    syscall_nr = nr;
    syscall_arg0 = a0;
    syscall_arg1 = a1;
    syscall_arg2 = a2;
    syscall_arg3 = a3;
    syscall_arg4 = a4;
    syscall_arg5 = a5;
    syscall_count++;
    return TEST_SYSCALL_RET;
}

void page_fault_handler(int pid, unsigned long fault_addr, bool is_write)
    __attribute__((export_name("page_fault_handler")));
void page_fault_handler(int pid, unsigned long fault_addr, bool is_write) {
    (void)pid;
    (void)fault_addr;
    (void)is_write;
}

void interrupt_handler(int pid, int vec)
    __attribute__((export_name("interrupt_handler")));
void interrupt_handler(int pid, int vec) {
    (void)pid;
    (void)vec;
}

void abi_process_switch(int pid)
    __attribute__((export_name("abi_process_switch")));
void abi_process_switch(int pid) { (void)wasp_process_run(pid, 0); }

int abi_syscall_check(int expected_pid, int unused)
    __attribute__((export_name("abi_syscall_check")));
int abi_syscall_check(int expected_pid, int unused) {
    (void)unused;
    return syscall_count == 1 && syscall_pid == expected_pid &&
           syscall_nr == TEST_SYSCALL_NR && syscall_arg0 == TEST_ARG0 &&
           syscall_arg1 == TEST_ARG1 && syscall_arg2 == TEST_ARG2 &&
           syscall_arg3 == TEST_ARG3 && syscall_arg4 == TEST_ARG4 &&
           syscall_arg5 == TEST_ARG5;
}

int abi_process_alive(int a, int b)
    __attribute__((export_name("abi_process_alive")));
int abi_process_alive(int a, int b) {
    (void)a;
    (void)b;
    return 42;
}
