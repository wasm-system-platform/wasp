/* ABI regression support for process switching.
 *
 * The kernel module exports a function that starts a previously loaded process
 * through the real process.run import, plus the handlers required by the WASP
 * kernel ABI.  The child process writes a marker into its own memory so the
 * test can verify that it actually executed in its own context.
 */

#include <stdbool.h>
#include <stdint.h>

int wasp_process_run(int pid, int execve_stack)
    __attribute__((import_module("process"), import_name("run")));

int sys_call_handler(int pid, int nr, int a0, int a1, int a2, int a3, int a4,
                     int a5) __attribute__((export_name("sys_call_handler")));
int sys_call_handler(int pid, int nr, int a0, int a1, int a2, int a3, int a4,
                     int a5) {
    (void)pid;
    (void)nr;
    (void)a0;
    (void)a1;
    (void)a2;
    (void)a3;
    (void)a4;
    (void)a5;
    return 0;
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

int abi_process_alive(int a, int b)
    __attribute__((export_name("abi_process_alive")));
int abi_process_alive(int a, int b) {
    (void)a;
    (void)b;
    return 42;
}
