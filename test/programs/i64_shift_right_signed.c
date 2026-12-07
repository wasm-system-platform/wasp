/* Shift a 64-bit value right by a runtime amount. */
static volatile long long value = 9;
static volatile int amount = 3;

int main(void) {
    long long shifted = value >> amount;
    if (shifted == 1)
        return 7;
    return 3;
}
