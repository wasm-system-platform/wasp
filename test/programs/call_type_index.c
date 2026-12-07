/* Force calls to functions whose function indices are larger than the number
 * of distinct function types. This catches call stack-effect lookups that use
 * a function index against the type declaration table. */
static int seed(int m, int n) {
    if (m == 0)
        return n + 1;
    if (n == 0)
        return seed(m - 1, 1);
    return seed(m - 1, seed(m, n - 1));
}

__attribute__((optnone)) static int f3(int n) {
    if (n)
        return n + f3(n - 1);
    return 13;
}

__attribute__((optnone)) static int f5(int n) {
    if (n)
        return n + f5(n - 1);
    return 15;
}

int main(void) {
    int n = seed(2, 3);
    int other = seed(1, 3);
    return f5(n + 1) + f3(n) + other;
}
