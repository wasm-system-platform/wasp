/* Compare two signed 64-bit values with greater-than. */
static volatile long long table[2] = {9, 6};

int main(void) {
    if (table[0] > table[1])
        return 7;
    return 3;
}
