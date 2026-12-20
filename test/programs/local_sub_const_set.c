/* Store the result of subtracting a constant from one local into another. */
static int seed(int m, int n) {
    if (m == 0)
        return n + 1;
    if (n == 0)
        return seed(m - 1, 1);
    return seed(m - 1, seed(m, n - 1));
}

static volatile int sink;

__attribute__((optnone)) static int touch(int n) {
    sink = sink + 1;
    if (n)
        return touch(n - 1) + 1;
    return 0;
}

static int f(int b, int n) {
    touch(b);
    int a = b - 3;
    while (n) {
        sink = sink + a;
        n -= 1;
    }
    return a + b;
}

int main(void) { return f(seed(2, 3), seed(1, 3)); }
