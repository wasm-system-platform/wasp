/* Count set bits in a 32-bit value. */
static volatile unsigned int value = 0xF0F0u;

int main(void) {
    int count = __builtin_popcount(value);
    if (count == 8)
        return 7;
    return 3;
}
