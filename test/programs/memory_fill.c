/* An uninitialized static array makes clang emit a start function that zeroes
 * BSS with `memory.fill`. The volatile read forces the array to stay in linear
 * memory, and the expected value also verifies that the fill happened. */
static volatile int table[16];

int main(void) { return table[3] + 7; }
