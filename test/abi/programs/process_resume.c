/* ABI regression support for process resumption after clone/fork.
 *
 * The kernel module handles a test clone syscall through the real process.clone
 * import and later resumes the cloned process through the real process.resume
 * import.  The parent and each child run the same process module and record
 * their syscall result and stack/local guards in their own linear memory.
 */

#include <stdbool.h>
#include <stdint.h>

#define TEST_CLONE_SYSCALL 77

int wasp_process_run(int pid, int execve_stack)
    __attribute__((import_module("process"), import_name("run")));
int wasp_process_clone(int pid, int* child_pid_out)
    __attribute__((import_module("process"), import_name("clone")));
int wasp_process_resume(int pid, int retval)
    __attribute__((import_module("process"), import_name("resume")));

int sys_call_handler(int pid, int nr, int a0, int a1, int a2, int a3, int a4,
                     int a5) __attribute__((export_name("sys_call_handler")));
int sys_call_handler(int pid, int nr, int a0, int a1, int a2, int a3, int a4,
                     int a5) {
    (void)a0;
    (void)a1;
    (void)a2;
    (void)a3;
    (void)a4;
    (void)a5;

    if (nr != TEST_CLONE_SYSCALL)
        return -1;

    int child_pid = -1;
    int result = wasp_process_clone(pid, &child_pid);
    if (result != 0)
        return result;

    return child_pid;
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

void abi_start_parent(int pid) __attribute__((export_name("abi_start_parent")));
void abi_start_parent(int pid) { (void)wasp_process_run(pid, 0); }

void abi_resume_child(int pid) __attribute__((export_name("abi_resume_child")));
void abi_resume_child(int pid) { (void)wasp_process_resume(pid, 0); }
