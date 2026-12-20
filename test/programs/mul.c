/* Exercise integer multiplication with operands that the compiler cannot
 * constant-fold away. */
static int seed(int m, int n) {
    if (m == 0)
        return n + 1;
    if (n == 0)
        return seed(m - 1, 1);
    return seed(m - 1, seed(m, n - 1));
}

int main(void) {
    int left = seed(2, 3);
    int right = seed(1, 4);
    return left * right;
}
