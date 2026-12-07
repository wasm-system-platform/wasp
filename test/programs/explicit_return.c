/* Multiple early returns in an unoptimized function produce the WebAssembly
 * `return` instruction. */
static volatile int input = 9;

static int choose(int n) {
    if (n == 5)
        return 11;
    if (n == 8)
        return 22;
    return n + 3;
}

int main(void) { return choose(input); }
