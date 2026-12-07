/* Load a signed 32-bit value and widen it into a 64-bit memory slot. */
static volatile int input = -9;
static volatile long long output;

int main(void) {
    output = input;
    long long value = output;
    if (value == -9)
        return 7;
    return 3;
}
