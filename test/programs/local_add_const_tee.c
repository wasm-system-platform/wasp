/* A call between the initial value and `x += 3` keeps x in a wasm local,
 * producing the fused `local.get; const; add; local.tee` sequence. */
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

int main(void) {
    int x = seed(2, 3);
    touch(seed(1, 1));
    x += 3;
    sink = x;
    return x + sink;
}
