/* Store a byte through a runtime-computed array index and verify it by reading
 * the same element back. */
static volatile unsigned char table[16] = {
    0, 1, 2, 3, 4, 5, 6, 7, 8, 9, 10, 11, 12, 13, 14, 15,
};

static int seed(int m, int n) {
    if (m == 0)
        return n + 1;
    if (n == 0)
        return seed(m - 1, 1);
    return seed(m - 1, seed(m, n - 1));
}

int main(void) {
    table[seed(1, 1)] = (unsigned char)seed(2, 3);
    return table[3];
}
