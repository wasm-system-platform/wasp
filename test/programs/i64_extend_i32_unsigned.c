/* Zero-extend a 32-bit value to 64 bits and force the full value to memory. */
static int seed(int m, int n) {
    if (m == 0)
        return n + 1;
    if (n == 0)
        return seed(m - 1, 1);
    return seed(m - 1, seed(m, n - 1));
}

static volatile long long output;

int main(void) {
    unsigned n = (unsigned)seed(2, 3);
    output = n;
    long long value = output;
    if (value == 9)
        return 7;
    return 3;
}
