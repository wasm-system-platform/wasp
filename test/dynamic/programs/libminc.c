/* Minimal shared library used by the dynamic-linking ABI tests.
 *
 * It intentionally avoids libc: only the real WASP sys.call import is used
 * for printing and memory mapping.
 */
#include "wasp_abi.h"

static int minc_state = 17;

int minc_add(int a, int b) { return a + b; }

int minc_sub(int a, int b) { return a - b; }

int minc_mul(int a, int b) { return a * b; }

int minc_get_state(void) { return minc_state; }

void minc_set_state(int value) { minc_state = value; }

void* minc_map_memory(unsigned int length) {
    const int address = wasp_sys_call(
        WASP_SYS_mmap2, 0, (int)length, WASP_PROT_READ | WASP_PROT_WRITE,
        WASP_MAP_PRIVATE | WASP_MAP_ANONYMOUS, -1, 0);
    return (void*)(intptr_t)address;
}

int minc_print(const char* text) {
    unsigned int length = 0;
    while (text[length] != '\0')
        length++;

    return wasp_sys_call(WASP_SYS_write, 1, (int)(uintptr_t)text, (int)length,
                         0, 0, 0);
}

int minc_call_callback(int (*callback)(int), int value) {
    return callback(value);
}

void _initialize(void) {}
