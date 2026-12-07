/* Load an unsigned byte and widen it into a 64-bit memory slot. */
static volatile unsigned char input = 200;
static volatile long long output;

int main(void) {
    output = input;
    long long value = output;
    if (value == 200)
        return 7;
    return 3;
}
