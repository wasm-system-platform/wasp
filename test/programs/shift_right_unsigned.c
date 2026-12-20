/* Exercise an unsigned right shift with a runtime shift count. */
static int seed(int m, int n) {
    if (m == 0)
        return n + 1;
    if (n == 0)
        return seed(m - 1, 1);
    return seed(m - 1, seed(m, n - 1));
}

int main(void) {
    unsigned value = (unsigned)seed(2, 3);
    unsigned amount = (unsigned)seed(1, 1);
    return (int)(value >> amount);
}
