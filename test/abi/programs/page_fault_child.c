/* Child program used by the userspace page-fault ABI test.
 *
 * It writes to an initially unmapped virtual page and reads the value back
 * after the kernel has mapped the page.  The result and a guard check are
 * recorded in the child's own linear memory for host-side validation.
 */

#include <stdint.h>

#define PAGE_FAULT_VIRT_ADDR 0x80000000u
#define PAGE_FAULT_MARKER_ADDR 0x2000u
#define PAGE_FAULT_RESULT_ADDR 0x2004u
#define PAGE_FAULT_GUARD_ADDR 0x2008u

#define PAGE_FAULT_MARKER_VALUE 0xC0DEF00Du
#define PAGE_FAULT_STORE_VALUE 0xA5A5F00Du
#define PAGE_FAULT_GUARD0 0x11223344u
#define PAGE_FAULT_GUARD1 0x55667788u

void _start(void) __attribute__((export_name("_start")));
void _start(void) {
    volatile uint32_t guard0 = PAGE_FAULT_GUARD0;
    volatile uint32_t guard1 = PAGE_FAULT_GUARD1;
    const uint32_t guard_check = guard0 ^ guard1;

    *(volatile uint32_t*)PAGE_FAULT_MARKER_ADDR = PAGE_FAULT_MARKER_VALUE;

    volatile uint32_t* target =
        (volatile uint32_t*)(uintptr_t)PAGE_FAULT_VIRT_ADDR;
    *target = PAGE_FAULT_STORE_VALUE;

    *(volatile uint32_t*)PAGE_FAULT_RESULT_ADDR = *target;
    *(volatile uint32_t*)PAGE_FAULT_GUARD_ADDR = guard_check ^ guard0 ^ guard1;
}
