/* Compare two unsigned 64-bit values with less-or-equal. */
static volatile unsigned long long table[2] = {6, 9};

int main(void) {
    if (table[0] <= table[1])
        return 7;
    return 3;
}
