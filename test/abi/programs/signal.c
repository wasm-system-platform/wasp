/* ABI regression support for process.signal delivery.
 *
 * The kernel module starts a process and forwards a test syscall to the real
 * process.signal import, which invokes the process's signal handler and then
 * resumes the interrupted syscall execution.
 */
#include <stdbool.h>
#include <stdint.h>

#define TEST_SIGNAL_SYSCALL 90

int wasp_process_run(int pid, int execve_stack)
    __attribute__((import_module("process"), import_name("run")));
int wasp_process_signal(int pid, int handler_idx, int signum)
    __attribute__((import_module("process"), import_name("signal")));

static volatile int target_pid = -1;
static volatile int signal_calls;
static volatile int last_pid = -1;
static volatile int last_handler_idx = -1;
static volatile int last_signum = -1;
static volatile int failed;

int sys_call_handler(int pid, int nr, int a0, int a1, int a2, int a3, int a4,
                     int a5) __attribute__((export_name("sys_call_handler")));
int sys_call_handler(int pid, int nr, int a0, int a1, int a2, int a3, int a4,
                     int a5) {
    (void)a2;
    (void)a3;
    (void)a4;
    (void)a5;

    if (pid != target_pid) {
        failed = 1;
        return -1;
    }

    if (nr != TEST_SIGNAL_SYSCALL)
        return -1;

    signal_calls++;
    last_pid = pid;
    last_handler_idx = a0;
    last_signum = a1;

    int result = wasp_process_signal(pid, a0, a1);
    if (result != 0)
        failed = 1;
    return result;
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

void abi_start_process(int pid)
    __attribute__((export_name("abi_start_process")));
void abi_start_process(int pid) {
    target_pid = pid;
    signal_calls = 0;
    last_pid = -1;
    last_handler_idx = -1;
    last_signum = -1;
    failed = 0;
    (void)wasp_process_run(pid, 0);
}

int abi_signal_check(int expected_pid, int unused)
    __attribute__((export_name("abi_signal_check")));
int abi_signal_check(int expected_pid, int unused) {
    (void)unused;

    if (failed)
        return 0;
    if (signal_calls != 2)
        return 0;
    if (last_pid != expected_pid)
        return 0;
    if (last_handler_idx < 0)
        return 0;
    if (last_signum != 7)
        return 0;

    return 1;
}
