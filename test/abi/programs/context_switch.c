/* ABI regression test for kernel context switching.
 *
 * Creates two nested trampoline contexts, switches main -> A -> B -> A -> main
 * through the real context.create/context.switch ABI, and verifies ordering
 * and continuation resumption.
 */
#include <stdbool.h>
#include <stdint.h>

int wasp_context_get(void)
    __attribute__((import_module("context"), import_name("get")));
int wasp_context_create(int entry_func_idx, int param1, int* cid_out)
    __attribute__((import_module("context"), import_name("create")));
int wasp_context_switch(int next_id)
    __attribute__((import_module("context"), import_name("switch")));

static volatile int main_cid = -1;
static volatile int a_cid = -1;
static volatile int b_cid = -1;
static volatile int seq;
static volatile int failed;

static void table_anchor(int unused) { (void)unused; }
static void (*volatile table_anchor_ptr)(int) = table_anchor;

static void switch_trampoline(int param) {
    if (param == 100) {
        seq = seq * 10 + 1;

        int cid_b = -1;
        const int entry = (int)(uintptr_t)&switch_trampoline;
        if (wasp_context_create(entry, 200, &cid_b) != 0 || cid_b < 0) {
            failed = 1;
            (void)wasp_context_switch(main_cid);
            return;
        }
        b_cid = cid_b;

        if (wasp_context_switch(cid_b) != 0)
            failed = 1;

        seq = seq * 10 + 3;
        (void)wasp_context_switch(main_cid);
    } else {
        seq = seq * 10 + 2;
        if (wasp_context_switch(a_cid) != 0)
            failed = 1;
    }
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
    return -1;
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

int abi_context_switch_test(int a, int b)
    __attribute__((export_name("abi_context_switch_test")));
int abi_context_switch_test(int a, int b) {
    (void)a;
    (void)b;

    main_cid = wasp_context_get();
    a_cid = -1;
    b_cid = -1;
    seq = 0;
    failed = 0;

    table_anchor_ptr(0);

    const int entry = (int)(uintptr_t)&switch_trampoline;
    if (wasp_context_create(entry, 100, &a_cid) != 0 || a_cid < 0)
        return 1;

    if (wasp_context_switch(a_cid) != 0)
        return 2;

    if (failed || b_cid < 0 || seq != 123)
        return 3;

    return 0;
}
