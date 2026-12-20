/* Divide two 64-bit values loaded from volatile memory. */
static volatile long long table[2] = {54, 6};

int main(void) {
    long long value = table[0] / table[1];
    if (value == 9)
        return 7;
    return 3;
}
