/* Truncate a 64-bit value into a 16-bit store. */
static volatile long long input = 0x123456789LL;
static volatile short output;

int main(void) {
    output = input;
    short value = output;
    if (value == 0x6789)
        return 7;
    return 3;
}
