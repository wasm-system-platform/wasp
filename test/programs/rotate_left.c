/* Rotate a 32-bit value left by a runtime amount. */
static volatile unsigned int value = 0x12345678u;
static volatile unsigned int amount = 8u;

int main(void) {
    return (int)__builtin_rotateleft32(value, amount);
}
