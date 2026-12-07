/* Pass a truncated 16-bit value to a function, forcing sign extension. */
static volatile int input = 40000;

static int below(short value) { return value < -100; }

int main(void) {
    int n = input;
    if (below((short)n))
        return 7;
    return 3;
}
