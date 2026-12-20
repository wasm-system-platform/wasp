/* Truncate a 64-bit value into an 8-bit store. */
static volatile long long input = 0x123456789LL;
static volatile signed char output;

int main(void) {
    output = input;
    signed char value = output;
    if (value == 0x89)
        return 7;
    return 3;
}
