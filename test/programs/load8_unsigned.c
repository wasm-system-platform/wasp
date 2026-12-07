/* Read an unsigned byte from a statically initialized array at a runtime
 * index. The value 200 would be negative if loaded as signed. */
static unsigned char table[16] = {0,   1,   2,   3,   4,   5,   6,   7,
                                  8,   200, 10,  11,  12,  13,  14,  15};

static int seed(int m, int n) {
    if (m == 0)
        return n + 1;
    if (n == 0)
        return seed(m - 1, 1);
    return seed(m - 1, seed(m, n - 1));
}

int main(void) {
    int index = seed(2, 3);
    return table[index];
}
