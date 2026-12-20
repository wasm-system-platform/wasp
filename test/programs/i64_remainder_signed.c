/* Compute the signed 64-bit remainder of two loaded values. */
static volatile long long table[2] = {55, 6};

int main(void) {
    long long value = table[0] % table[1];
    if (value == 1)
        return 7;
    return 3;
}
