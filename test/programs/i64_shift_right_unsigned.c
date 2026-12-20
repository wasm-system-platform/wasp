/* Shift a 64-bit unsigned value right by a runtime amount. */
static volatile unsigned long long value = 9;
static volatile int amount = 3;

int main(void) {
    unsigned long long shifted = value >> amount;
    if (shifted == 1)
        return 7;
    return 3;
}
