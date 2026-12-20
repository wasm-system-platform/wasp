/* A loop with a conditional break generates a br_if whose target is the
 * enclosing block rather than a loop placeholder. */
static int seed(int m, int n) {
    if (m == 0)
        return n + 1;
    if (n == 0)
        return seed(m - 1, 1);
    return seed(m - 1, seed(m, n - 1));
}

__attribute__((optnone)) static int loop(int n) {
    int total = 0;
    while (n) {
        if (n == 5)
            break;
        total += n;
        n -= 1;
    }
    return total;
}

int main(void) { return loop(seed(2, 3)); }
