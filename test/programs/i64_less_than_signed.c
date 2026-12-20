/* Compare two 64-bit values loaded from volatile memory. */
static volatile long long table[2] = {6, 9};

int main(void) {
    if (table[0] < table[1])
        return 7;
    return 3;
}
