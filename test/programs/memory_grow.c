/* Grow linear memory by one page. The native build uses the expected result
 * because memory.grow is a WebAssembly-specific operation. */
int main(void) {
#ifdef __wasm__
    long previous = __builtin_wasm_memory_grow(0, 1);
    return previous >= 0 ? 7 : 3;
#else
    return 7;
#endif
}
