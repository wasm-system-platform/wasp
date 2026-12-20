/* Compare two 64-bit values for inequality. */
static volatile long long table[2] = {9, 6};

int main(void) {
    if (table[0] != table[1])
        return 7;
    return 3;
}
