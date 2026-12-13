/* Child program used by the process-switch ABI test.  It writes a marker into
 * its own linear memory; the parent test inspects that memory afterwards. */

#include <stdint.h>

#define PROCESS_CHILD_MARKER_ADDR 0x2000u
#define PROCESS_CHILD_MARKER_VALUE 0xC0DEF00Du

void _start(void) __attribute__((export_name("_start")));
void _start(void) {
    *(volatile uint32_t*)PROCESS_CHILD_MARKER_ADDR = PROCESS_CHILD_MARKER_VALUE;
}
