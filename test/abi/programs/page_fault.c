/* ABI regression support for page faults raised by a userspace process.
 *
 * The kernel module creates a fresh MMU table and starts a child process while
 * that table is active.  The child writes to an unmapped virtual page, so the
 * fault is delivered from the process context.  The handler maps the missing
 * page into the table, after which the child's original store and read-back
 * complete normally.
 */

#include <stdbool.h>
#include <stdint.h>

#define PAGE 65536u
#define VIRT_BASE 0x80000000u
#define PROT_WRITE 1
#define EXPECTED_VALUE 0xA5A5F00Du

int wasp_process_run(int pid, int execve_stack)
    __attribute__((import_module("process"), import_name("run")));
int wasp_mmu_create_table(int* tid)
    __attribute__((import_module("mmu"), import_name("create_table")));
int wasp_mmu_destroy_table(int tid)
    __attribute__((import_module("mmu"), import_name("destroy_table")));
int wasp_mmu_switch_table(int tid)
    __attribute__((import_module("mmu"), import_name("switch_table")));
int wasp_mmu_active_table(void)
    __attribute__((import_module("mmu"), import_name("active_table")));
int wasp_mmu_map_page(int tid, unsigned long virt_addr, unsigned long offset,
                      int prot)
    __attribute__((import_module("mmu"), import_name("map_page")));

static unsigned char backing[PAGE] __attribute__((aligned(PAGE)));

static int test_tid = -1;
static int original_tid;
static int test_pid;
static int fault_count;
static int fault_pid;
static unsigned long fault_address;
static int fault_is_write;
static int handler_failed;

void page_fault_handler(int pid, unsigned long fault_addr, bool is_write)
    __attribute__((export_name("page_fault_handler")));
void page_fault_handler(int pid, unsigned long fault_addr, bool is_write) {
    fault_count++;
    fault_pid = pid;
    fault_address = fault_addr;
    fault_is_write = is_write ? 1 : 0;

    unsigned long virt_page = fault_addr & ~(unsigned long)(PAGE - 1);

    if (virt_page != VIRT_BASE || test_tid < 0) {
        handler_failed = 1;
        return;
    }

    if (wasp_mmu_map_page(test_tid, virt_page,
                          (unsigned long)(uintptr_t)backing, PROT_WRITE) != 0)
        handler_failed = 1;
}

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

void interrupt_handler(int pid, int port)
    __attribute__((export_name("interrupt_handler")));
void interrupt_handler(int pid, int port) {
    (void)pid;
    (void)port;
}

void abi_userspace_fault(int pid)
    __attribute__((export_name("abi_userspace_fault")));
void abi_userspace_fault(int pid) {
    int tid = -1;

    test_pid = pid;
    fault_count = 0;
    fault_pid = -1;
    fault_address = 0;
    fault_is_write = -1;
    handler_failed = 0;

    original_tid = wasp_mmu_active_table();
    if (wasp_mmu_create_table(&tid) != 0) {
        handler_failed = 1;
        return;
    }

    test_tid = tid;

    if (wasp_mmu_switch_table(tid) != 0) {
        handler_failed = 1;
        return;
    }

    wasp_process_run(pid, 0);
}

int abi_page_fault_check(int expected_addr, int expected_write)
    __attribute__((export_name("abi_page_fault_check")));
int abi_page_fault_check(int expected_addr, int expected_write) {
    int ok = fault_count == 1 && fault_pid == test_pid &&
             fault_address == (unsigned long)(uint32_t)expected_addr &&
             fault_is_write == (expected_write != 0) && !handler_failed &&
             *(volatile uint32_t*)backing == EXPECTED_VALUE;

    if (test_tid >= 0) {
        wasp_mmu_switch_table(original_tid);
        wasp_mmu_destroy_table(test_tid);
        test_tid = -1;
    }

    return ok;
}
