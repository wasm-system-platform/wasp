/* Exercise a signed right shift with a runtime shift count. */
static int seed(int m, int n) {
    if (m == 0)
        return n + 1;
    if (n == 0)
        return seed(m - 1, 1);
    return seed(m - 1, seed(m, n - 1));
}

int main(void) {
    int value = seed(2, 3);
    int amount = seed(1, 1);
    return value >> amount;
}
