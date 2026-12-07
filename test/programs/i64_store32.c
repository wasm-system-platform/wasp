/* Truncate a 64-bit value into a 32-bit store. */
static volatile long long input = 0x123456789LL;
static volatile int output;

int main(void) {
    output = input;
    int value = output;
    if (value == 0x23456789)
        return 7;
    return 3;
}
