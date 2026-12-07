/* Intentionally trap through a WebAssembly `unreachable` instruction. The
 * regression test runs this in a child process and expects the interpreter to
 * terminate with a trap rather than return a value. */
int main(void) { __builtin_unreachable(); }
