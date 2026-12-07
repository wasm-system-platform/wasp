/* A volatile local forces a real stack frame. Clang reads and updates the
 * mutable __stack_pointer WebAssembly global, then spills the value to the
 * linear-memory stack. */
static int seed(int m, int n) {
    if (m == 0)
        return n + 1;
    if (n == 0)
        return seed(m - 1, 1);
    return seed(m - 1, seed(m, n - 1));
}

static int use_stack(int n) {
    volatile int value = n;
    return value;
}

int main(void) { return use_stack(seed(2, 3)); }
