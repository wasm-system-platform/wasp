/* Minimal dynamically linked executable for the WASP load ABI tests.
 *
 * It drives libminc through stateless calls, shared mutable state, syscall
 * based printing and memory mapping, indirect callbacks, and nested calls
 * across module boundaries.
 */
#include "wasp_abi.h"

int minc_add(int a, int b);
int minc_sub(int a, int b);
int minc_mul(int a, int b);
int minc_get_state(void);
void minc_set_state(int value);
void* minc_map_memory(unsigned int length);
int minc_print(const char* text);
int minc_call_callback(int (*callback)(int), int value);

static const char kLibraryMessage[] = "libminc: hello from shared library\n";
static const char kPassMessage[] = "dynamic_exec: PASS\n";
static const char kFailMessage[] = "dynamic_exec: FAIL\n";

static volatile int test_failure;
static volatile int callback_calls;

static void expect(int condition, int code) {
    if (!condition && test_failure == 0)
        test_failure = code;
}

int dynamic_callback(int value)
    __attribute__((export_name("dynamic_callback")));
int dynamic_callback(int value) {
    callback_calls++;
    /* Nested call back into the shared library. */
    return minc_add(value, minc_mul(2, 5));
}

static void run_dynamic_tests(void) {
    test_failure = 0;
    callback_calls = 0;

    expect(minc_add(20, 22) == 42, 1);
    expect(minc_sub(50, 8) == 42, 2);
    expect(minc_mul(6, 7) == 42, 3);
    expect(minc_add(-10, 15) == 5, 4);

    expect(minc_get_state() == 17, 5);
    minc_set_state(41);
    expect(minc_get_state() == 41, 6);
    minc_set_state(minc_add(minc_get_state(), 1));
    expect(minc_get_state() == 42, 7);

    const int printed = minc_print(kLibraryMessage);
    expect(printed == (int)(sizeof(kLibraryMessage) - 1), 8);

    void* mapped = minc_map_memory(4096);
    const uintptr_t mapped_addr = (uintptr_t)mapped;
    expect(mapped != 0 && mapped != (void*)(intptr_t)-1 &&
               mapped_addr >= 0x80000000u,
           9);
    if (test_failure == 0) {
        volatile uint32_t* words = (volatile uint32_t*)mapped_addr;
        words[0] = 0xDEADBEEFu;
        words[1023] = 0xCAFEBABEu;
        expect(words[0] == 0xDEADBEEFu, 10);
        expect(words[1023] == 0xCAFEBABEu, 11);
    }

    expect(minc_call_callback(dynamic_callback, 32) == 42, 12);
    expect(callback_calls == 1, 13);

    minc_print(test_failure == 0 ? kPassMessage : kFailMessage);
}

void _start(void) __attribute__((export_name("_start")));
void _start(void) { run_dynamic_tests(); }
