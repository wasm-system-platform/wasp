/* Test whether a 64-bit value is zero. */
static volatile long long value = 0;

int main(void) {
    if (!value)
        return 7;
    return 3;
}
