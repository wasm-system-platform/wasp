/* Count leading zero bits in a runtime 64-bit value. */
static int seed(int m, int n) {
    if (m == 0)
        return n + 1;
    if (n == 0)
        return seed(m - 1, 1);
    return seed(m - 1, seed(m, n - 1));
}

int main(void) {
    unsigned long long value = (unsigned long long)seed(2, 3);
    return (int)__builtin_clzll(value);
}
