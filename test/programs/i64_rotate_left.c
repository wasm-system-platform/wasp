/* Rotate a 64-bit value left by a runtime amount. */
static volatile unsigned long long value = 9;
static volatile int amount = 3;

int main(void) {
    unsigned long long result =
        __builtin_rotateleft64(value, amount);
    if (result == 72)
        return 7;
    return 3;
}
