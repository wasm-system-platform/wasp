/* ABI regression test for i64.load through virtual-memory mappings.
 *
 * The module reads an initially unmapped virtual page, a value spanning a page
 * boundary whose second page is unmapped, and an already mapped page.  Each
 * fault must report a read access at the faulting address.
 */
#include <stdbool.h>
#include <stdint.h>

#define PAGE 65536u
#define VIRT_BASE 0x80000000u
#define NPAGES 2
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

static volatile unsigned char backing[NPAGES * PAGE]
    __attribute__((aligned(PAGE)));

static int test_tid;
static volatile int fault_count;
static volatile int handler_failed;
static volatile unsigned long fault_addresses[4];
static volatile int fault_writes[4];

static unsigned long page_phys(int idx) {
    return (unsigned long)(uintptr_t)&backing[idx * PAGE];
}

static uint64_t expected_u64(unsigned long index) {
    uint64_t value = 0;
    for (int i = 0; i < 8; i++)
        value |= (uint64_t)backing[index + i] << (8 * i);
    return value;
}

void page_fault_handler(int pid, unsigned long fault_addr, bool is_write)
    __attribute__((export_name("page_fault_handler")));
void page_fault_handler(int pid, unsigned long fault_addr, bool is_write) {
    (void)pid;

    if (fault_count < 4) {
        fault_addresses[fault_count] = fault_addr;
        fault_writes[fault_count] = is_write ? 1 : 0;
    }
    fault_count++;

    unsigned long virt_page = fault_addr & ~(unsigned long)(PAGE - 1);
    if (virt_page < VIRT_BASE || virt_page >= VIRT_BASE + NPAGES * PAGE) {
        handler_failed = 1;
        return;
    }

    int idx = (int)((virt_page - VIRT_BASE) / PAGE);
    if (wasp_mmu_map_page(test_tid, virt_page, page_phys(idx), PROT_WRITE) != 0)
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

static int run_test(void) {
    int original_tid = wasp_mmu_active_table();
    int tid = -1;

    for (uint32_t i = 0; i < sizeof(backing); i++)
        backing[i] = (unsigned char)((i * 37u + 0x5Au) & 0xFFu);

    fault_count = 0;
    handler_failed = 0;

    if (wasp_mmu_create_table(&tid) != 0)
        return 1;

    test_tid = tid;

    if (wasp_mmu_switch_table(tid) != 0)
        return 2;

    /* Unmapped page 0: the load faults and is retried after mapping. */
    const uint64_t expected0 = expected_u64(0x100);
    volatile uint64_t* first =
        (volatile uint64_t*)(uintptr_t)(VIRT_BASE + 0x100);
    const uint64_t value0 = *first;

    if (fault_count != 1)
        return 3;
    if (fault_addresses[0] != VIRT_BASE + 0x100)
        return 4;
    if (fault_writes[0] != 0)
        return 5;
    if (value0 != expected0)
        return 6;

    /* Load spanning the end of page 0 and the start of unmapped page 1. */
    const uint64_t expected1 = expected_u64(PAGE - 4);
    volatile uint64_t* edge =
        (volatile uint64_t*)(uintptr_t)(VIRT_BASE + PAGE - 4);
    const uint64_t value1 = *edge;

    if (fault_count != 2)
        return 7;
    if (fault_addresses[1] != VIRT_BASE + PAGE)
        return 8;
    if (fault_writes[1] != 0)
        return 9;
    if (value1 != expected1)
        return 10;

    /* A load from an already mapped page must not fault. */
    const uint64_t expected2 = expected_u64(0x300);
    volatile uint64_t* mapped =
        (volatile uint64_t*)(uintptr_t)(VIRT_BASE + 0x300);
    const uint64_t value2 = *mapped;

    if (fault_count != 2)
        return 11;
    if (value2 != expected2)
        return 12;

    if (handler_failed)
        return 13;

    if (wasp_mmu_switch_table(original_tid) != 0)
        return 14;
    if (wasp_mmu_destroy_table(tid) != 0)
        return 15;

    return 0;
}

int abi_test(int a, int b) __attribute__((export_name("abi_test")));
int abi_test(int a, int b) {
    (void)a;
    (void)b;
    return run_test();
}
