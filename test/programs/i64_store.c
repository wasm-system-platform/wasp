/* Store a 64-bit value into a volatile array and read the full value back. */
static volatile long long table[16] = {
    0, 1, 2, 3, 4, 5, 6, 7, 8, 9, 10, 11, 12, 13, 14, 15,
};

static int seed(int m, int n) {
    if (m == 0)
        return n + 1;
    if (n == 0)
        return seed(m - 1, 1);
    return seed(m - 1, seed(m, n - 1));
}

int main(void) {
    table[seed(1, 1)] = 0x123456789LL;
    long long value = table[3];
    if (value == 0x123456789LL)
        return 7;
    return 3;
}
