/* Exercise the fused `local.get; i32.const; i32.add; call` sequence.
 *
 * The helper is kept out of the optimizer so the call is not rewritten into a
 * closed-form loop, and the second seed call keeps the first value in a local.
 */
static int seed(int m, int n) {
    if (m == 0)
        return n + 1;
    if (n == 0)
        return seed(m - 1, 1);
    return seed(m - 1, seed(m, n - 1));
}

__attribute__((optnone)) static int sum(int n) {
    if (n)
        return n + sum(n - 1);
    return 0;
}

int main(void) {
    int n = seed(2, 3);
    int other = seed(1, 3);
    return sum(n + 1) + other;
}
