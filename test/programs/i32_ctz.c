/* Count trailing zero bits in a runtime 32-bit value. */
static int seed(int m, int n) {
    if (m == 0)
        return n + 1;
    if (n == 0)
        return seed(m - 1, 1);
    return seed(m - 1, seed(m, n - 1));
}

int main(void) {
    unsigned int value = (unsigned int)seed(2, 3);
    return __builtin_ctz(value);
}
