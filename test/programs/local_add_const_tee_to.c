/* Compute a new local from another local plus a constant and tee the result
 * into a different local. */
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
    int z = x + 3;
    sink = z;
    return x + z;
}
