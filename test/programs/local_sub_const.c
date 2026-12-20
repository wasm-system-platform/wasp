/* Accumulate a local by subtracting a constant inside a loop with a call. */
static int seed(int m, int n) {
    if (m == 0)
        return n + 1;
    if (n == 0)
        return seed(m - 1, 1);
    return seed(m - 1, seed(m, n - 1));
}

static volatile int sink;

__attribute__((optnone)) static int touch(int n) {
    sink = sink + n;
    if (n)
        return touch(n - 1) + 1;
    return 0;
}

static int f(int n) {
    int x = 100;
    while (n) {
        x -= 3;
        touch(x + n);
        n -= 1;
    }
    return x;
}

int main(void) { return f(seed(2, 3)); }
