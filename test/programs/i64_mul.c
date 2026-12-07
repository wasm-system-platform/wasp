/* Multiply two 64-bit values loaded from volatile memory. */
static volatile long long table[2] = {9, 6};

int main(void) {
    long long value = table[0] * table[1];
    if (value == 54)
        return 7;
    return 3;
}
