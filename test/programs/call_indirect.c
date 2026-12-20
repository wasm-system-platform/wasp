/* Dispatch through a real C function-pointer table. The runtime-selected index
 * prevents the compiler from replacing the indirect call with direct calls. */
static int seed(int m, int n) {
    if (m == 0)
        return n + 1;
    if (n == 0)
        return seed(m - 1, 1);
    return seed(m - 1, seed(m, n - 1));
}

static int add_one(int n) { return n + 1; }
static int add_two(int n) { return n + 2; }

typedef int (*fn)(int);
static fn table[2] = {add_one, add_two};

int main(void) {
    int index = seed(1, 1) & 1;
    return table[index](seed(2, 3));
}
