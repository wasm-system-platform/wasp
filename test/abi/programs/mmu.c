/* ABI regression test for the WASP MMU and page-fault interface.
 *
 * The module creates an MMU table, switches to it, and deliberately touches
 * unmapped virtual pages.  Its page_fault_handler establishes the mappings and
 * execution resumes.  The test exercises direct loads/stores, memory.fill,
 * memory.copy, zero-length operations and page-boundary crossings.
 */
#include <stdbool.h>
#include <stdint.h>

#define PAGE 65536u
#define VIRT_BASE 0x80000000u
#define NPAGES 5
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
static int runtime_zero = 0;
static volatile int runtime_copy_size = 8;
static volatile int runtime_fill_size = 16;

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

int abi_test(int a, int b) __attribute__((export_name("abi_test")));
static void run_abi_test(void) {
    int original_tid = wasp_mmu_active_table();
    int tid = -1;
    test_result = 0;
    test_failed = 0;
    fault_count = 0;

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
        volatile unsigned int* page0 =
            (volatile unsigned int*)(VIRT_BASE + 0x100);
        *page0 = 0x11223344u;
        if (*page0 != 0x11223344u)
            test_result = 4;
    }

    if (test_result == 0) {
        /* Write fault on page 1. */
        volatile unsigned int* page1 =
            (volatile unsigned int*)(VIRT_BASE + PAGE + 0x200);
        *page1 = 0x55667788u;
        if (*page1 != 0x55667788u)
            test_result = 5;
    }

    if (test_result == 0) {
        /* Read fault on page 2. */
        volatile unsigned int* page2 =
            (volatile unsigned int*)(VIRT_BASE + 2 * PAGE + 0x300);
        if (*page2 != 0)
            test_result = 6;
    }

    if (test_result == 0) {
        /* Prepare a deterministic source pattern at the end of page 2. */
        volatile unsigned int* src =
            (volatile unsigned int*)(VIRT_BASE + 2 * PAGE - 8);
        src[0] = 0x43424140u;
        src[1] = 0x47464544u;

        /* memory.copy across the end of page 2 into the unmapped page 3. */
        __builtin_memcpy((void*)(VIRT_BASE + 3 * PAGE),
                         (void*)(VIRT_BASE + 2 * PAGE - 8), runtime_copy_size);
        volatile unsigned int* copy_dst =
            (volatile unsigned int*)(VIRT_BASE + 3 * PAGE);
        if (copy_dst[0] != 0x43424140u || copy_dst[1] != 0x47464544u)
            test_result = 7;
    }

    if (test_result == 0) {
        /* memory.fill across the end of page 3 into the unmapped page 4. */
        __builtin_memset((void*)(VIRT_BASE + 4 * PAGE - 8), 0x5A,
                         runtime_fill_size);
        volatile unsigned int* fill_dst =
            (volatile unsigned int*)(VIRT_BASE + 4 * PAGE - 8);
        if (fill_dst[0] != 0x5A5A5A5Au || fill_dst[1] != 0x5A5A5A5Au ||
            fill_dst[2] != 0x5A5A5A5Au || fill_dst[3] != 0x5A5A5A5Au)
            test_result = 8;
    }

    if (test_result == 0) {
        /* Zero-length bulk operations must not touch or fault an unmapped
         * page. */
        int before_zero = fault_count;
        __builtin_memset((void*)(VIRT_BASE + 10 * PAGE), 0x11, runtime_zero);
        __builtin_memcpy((void*)(VIRT_BASE + 10 * PAGE),
                         (void*)(VIRT_BASE + 10 * PAGE), runtime_zero);
        if (fault_count != before_zero)
            test_result = 9;
    }

    if (test_result == 0) {
        /* page 1 write, page 2 read, page 3 copy destination, page 4 fill. */
        if (fault_count != 4)
            test_result = 10;
        if (test_failed)
            test_result = 11;
    }

    if (tid >= 0) {
        if (test_result == 0 && wasp_mmu_switch_table(original_tid) != 0)
            test_result = 12;
        if (test_result == 0 && wasp_mmu_destroy_table(tid) != 0)
            test_result = 13;
    }
}

int abi_test(int a, int b) __attribute__((export_name("abi_test")));
int abi_test(int a, int b) {
    (void)a;
    (void)b;
    run_abi_test();
    return test_result;
}
