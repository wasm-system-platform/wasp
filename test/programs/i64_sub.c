/* Subtract two 64-bit values loaded from volatile memory. */
static volatile long long table[2] = {9, 6};

int main(void) {
    long long difference = table[0] - table[1];
    if (difference == 3)
        return 7;
    return 3;
}
