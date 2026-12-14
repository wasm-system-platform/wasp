/* ABI regression test for i64.store32 through virtual-memory mappings.
 *
 * The module checks 32-bit truncation of a 64-bit value, untouched neighboring
 * bytes, recovery from an initially unmapped page, and a store crossing a page
 * boundary.
 */
#include <stdbool.h>
#include <stdint.h>

#define PAGE 65536u
#define VIRT_BASE 0x80000000u
#define NPAGES 2
#define PROT_WRITE 1
#define FILL_BYTE 0xAAu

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
static volatile uint64_t store_value = 0x1234567887654321ULL;
static volatile uint64_t edge_value = 0x00000000A1B2C3D4ULL;
static volatile uint64_t mapped_value = 0x000000005A6B7C8DULL;

static int test_tid;
static volatile int fault_count;
static volatile int handler_failed;
static volatile unsigned long fault_addresses[4];
static volatile int fault_writes[4];

static unsigned long page_phys(int idx) {
    return (unsigned long)(uintptr_t)&backing[idx * PAGE];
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
        backing[i] = FILL_BYTE;

    fault_count = 0;
    handler_failed = 0;

    if (wasp_mmu_create_table(&tid) != 0)
        return 1;

    test_tid = tid;

    if (wasp_mmu_switch_table(tid) != 0)
        return 2;

    /* Unmapped page 0: only the lower 32 bits of the i64 value are written. */
    volatile uint32_t* first =
        (volatile uint32_t*)(uintptr_t)(VIRT_BASE + 0x100);
    *first = (uint32_t)store_value;

    if (fault_count != 1)
        return 3;
    if (fault_addresses[0] != VIRT_BASE + 0x100)
        return 4;
    if (fault_writes[0] != 1)
        return 5;
    if (backing[0x100] != 0x21 || backing[0x101] != 0x43 ||
        backing[0x102] != 0x65 || backing[0x103] != 0x87)
        return 6;
    if (backing[0x0FF] != FILL_BYTE || backing[0x104] != FILL_BYTE ||
        backing[0x105] != FILL_BYTE || backing[0x106] != FILL_BYTE ||
        backing[0x107] != FILL_BYTE)
        return 7;

    /* Store spanning the end of page 0 into initially unmapped page 1. */
    volatile uint32_t* edge =
        (volatile uint32_t*)(uintptr_t)(VIRT_BASE + PAGE - 2);
    *edge = (uint32_t)edge_value;

    if (fault_count != 2)
        return 8;
    if (fault_addresses[1] != VIRT_BASE + PAGE)
        return 9;
    if (fault_writes[1] != 1)
        return 10;
    if (backing[PAGE - 2] != 0xD4 || backing[PAGE - 1] != 0xC3 ||
        backing[PAGE] != 0xB2 || backing[PAGE + 1] != 0xA1)
        return 11;
    if (backing[PAGE - 3] != FILL_BYTE || backing[PAGE + 2] != FILL_BYTE)
        return 12;

    /* A store into an already mapped page must not fault. */
    volatile uint32_t* mapped =
        (volatile uint32_t*)(uintptr_t)(VIRT_BASE + 0x200);
    *mapped = (uint32_t)mapped_value;

    if (fault_count != 2)
        return 13;
    if (backing[0x200] != 0x8D || backing[0x201] != 0x7C ||
        backing[0x202] != 0x6B || backing[0x203] != 0x5A)
        return 14;
    if (backing[0x1FF] != FILL_BYTE || backing[0x204] != FILL_BYTE)
        return 15;

    if (handler_failed)
        return 16;

    if (wasp_mmu_switch_table(original_tid) != 0)
        return 17;
    if (wasp_mmu_destroy_table(tid) != 0)
        return 18;

    return 0;
}

int abi_test(int a, int b) __attribute__((export_name("abi_test")));
int abi_test(int a, int b) {
    (void)a;
    (void)b;
    return run_test();
}
