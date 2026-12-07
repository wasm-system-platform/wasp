/* Load an unsigned 16-bit value and widen it into a 64-bit memory slot. */
static volatile unsigned short input = 40000;
static volatile long long output;

int main(void) {
    output = input;
    long long value = output;
    if (value == 40000)
        return 7;
    return 3;
}
