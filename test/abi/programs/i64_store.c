/* ABI regression test for virtual-memory i64.store in the action2 path. */
#include <stdbool.h>
#include <stdint.h>

#define PAGE 65536u
#define VIRT_BASE 0x80000000u
#define NPAGES 3
#define PROT_WRITE 1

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

static unsigned char backing[NPAGES * PAGE] __attribute__((aligned(PAGE)));

static int test_tid;
static int fault_count;
static int test_failed;
static int test_result;

static unsigned long page_phys(int idx) {
    return (unsigned long)(uintptr_t)&backing[idx * PAGE];
}

void page_fault_handler(int pid, unsigned long fault_addr, bool is_write)
    __attribute__((export_name("page_fault_handler")));
void page_fault_handler(int pid, unsigned long fault_addr, bool is_write) {
    (void)pid;
    (void)is_write;

    unsigned long virt_page = fault_addr & ~(unsigned long)(PAGE - 1);
    int idx = (int)((virt_page - VIRT_BASE) / PAGE);
    fault_count++;

    if (fault_addr < VIRT_BASE || idx < 0 || idx >= NPAGES) {
        test_failed = 1;
        if (wasp_mmu_map_page(test_tid, virt_page, page_phys(0), PROT_WRITE) !=
            0)
            test_failed = 1;
        return;
    }

    if (wasp_mmu_map_page(test_tid, virt_page, page_phys(idx), PROT_WRITE) != 0)
        test_failed = 1;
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

static void run_i64_store_test(void) {
    int original_tid = wasp_mmu_active_table();
    int tid = -1;

    test_result = 0;
    fault_count = 0;
    test_failed = 0;

    if (wasp_mmu_create_table(&tid) != 0)
        test_result = 1;

    if (test_result == 0) {
        test_tid = tid;
        if (wasp_mmu_map_page(tid, VIRT_BASE, page_phys(0), PROT_WRITE) != 0)
            test_result = 2;
    }

    if (test_result == 0 && wasp_mmu_switch_table(tid) != 0)
        test_result = 3;

    if (test_result == 0) {
        volatile uint64_t value = 0x0123456789ABCDEFull;
        volatile uint64_t* ptr = (volatile uint64_t*)(VIRT_BASE + 0x100);
        *ptr = value;

        uint32_t lo = *(volatile uint32_t*)(VIRT_BASE + 0x100);
        uint32_t hi = *(volatile uint32_t*)(VIRT_BASE + 0x104);
        if (lo != 0x89ABCDEFu || hi != 0x01234567u)
            test_result = 4;
    }

    if (test_result == 0) {
        volatile uint64_t value = 0xFEDCBA9876543210ull;
        volatile uint64_t* ptr = (volatile uint64_t*)(VIRT_BASE + 2 * PAGE - 4);
        *ptr = value;

        uint32_t lo = *(volatile uint32_t*)(VIRT_BASE + 2 * PAGE - 4);
        uint32_t hi = *(volatile uint32_t*)(VIRT_BASE + 2 * PAGE);
        if (lo != 0x76543210u || hi != 0xFEDCBA98u)
            test_result = 5;
        if (fault_count != 2)
            test_result = 6;
        if (test_failed)
            test_result = 7;
    }

    if (tid >= 0) {
        if (test_result == 0 && wasp_mmu_switch_table(original_tid) != 0)
            test_result = 8;
        if (test_result == 0 && wasp_mmu_destroy_table(tid) != 0)
            test_result = 9;
    }
}

int abi_i64_store(int a, int b) __attribute__((export_name("abi_i64_store")));
int abi_i64_store(int a, int b) {
    (void)a;
    (void)b;
    run_i64_store_test();
    return test_result;
}
