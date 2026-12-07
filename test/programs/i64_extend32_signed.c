/* Sign-extend the low 32 bits of a 64-bit value. */
static volatile long long input = 0x123456789LL;
static volatile long long output;

int main(void) {
    output = (long long)(int)input;
    long long value = output;
    if (value == 0x23456789)
        return 7;
    return 3;
}
