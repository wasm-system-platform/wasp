/* Truncate a 64-bit value to 32 bits. Compiled unoptimized to keep the
 * explicit i32.wrap_i64 instruction. */
static volatile long long value = 0x123456789LL;

int main(void) { return (int)value; }
