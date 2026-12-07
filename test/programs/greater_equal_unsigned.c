/* Exercise unsigned greater-or-equal comparison with runtime operands. */
static int seed(int m, int n) {
    if (m == 0)
        return n + 1;
    if (n == 0)
        return seed(m - 1, 1);
    return seed(m - 1, seed(m, n - 1));
}

int main(void) {
    unsigned left = (unsigned)seed(2, 3);
    unsigned right = (unsigned)seed(1, 4);
    return left >= right;
}
