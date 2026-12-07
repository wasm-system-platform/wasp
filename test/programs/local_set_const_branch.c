/* An optimized switch assigns constants on individual cases and branches out
 * of the switch, producing `i32.const; local.set; br` fused sequences. */
static int seed(int m, int n) {
    if (m == 0)
        return n + 1;
    if (n == 0)
        return seed(m - 1, 1);
    return seed(m - 1, seed(m, n - 1));
}

static int classify(int n) {
    int result = 0;
    switch (n) {
    case 5:
        result = 42;
        break;
    case 13:
        result = 43;
        break;
    default:
        result = n;
        break;
    }
    return result * result + n;
}

int main(void) { return classify(seed(2, 3)); }
