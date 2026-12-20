/* Pass a truncated 8-bit value to a function, forcing sign extension. */
static volatile int input = 200;

static int below(signed char value) { return value < -1; }

int main(void) {
    int n = input;
    if (below((signed char)n))
        return 7;
    return 3;
}
