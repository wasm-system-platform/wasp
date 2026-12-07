/* Load a 64-bit element from a volatile array and compare the full value. */
static volatile long long table[16] = {
    10, 11, 12, 13, 14, 15, 16, 17,
    18, 0x123456789LL, 20, 21, 22, 23, 24, 25,
};

static int seed(int m, int n) {
    if (m == 0)
        return n + 1;
    if (n == 0)
        return seed(m - 1, 1);
    return seed(m - 1, seed(m, n - 1));
}

int main(void) {
    int index = seed(2, 3);
    long long value = table[index];
    if (value == 0x123456789LL)
        return 7;
    return 3;
}
