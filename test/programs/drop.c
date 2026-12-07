/* Call a side-effecting helper and intentionally ignore its return value,
 * which emits a WebAssembly drop. */
static int seed(int m, int n) {
    if (m == 0)
        return n + 1;
    if (n == 0)
        return seed(m - 1, 1);
    return seed(m - 1, seed(m, n - 1));
}

static volatile int sink;

__attribute__((optnone)) static int f(int n) {
    sink = sink + 1;
    if (n)
        return f(n - 1) + 1;
    return 0;
}

int main(void) {
    int n = seed(2, 3);
    f(n);
    return 7;
}
