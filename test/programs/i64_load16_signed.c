/* Load a signed 16-bit value and widen it into a 64-bit memory slot. */
static volatile short input = -9;
static volatile long long output;

int main(void) {
    output = input;
    long long value = output;
    if (value == -9)
        return 7;
    return 3;
}
