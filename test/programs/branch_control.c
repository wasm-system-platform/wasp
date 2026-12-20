/* Exercise runtime branch stack-pointer handling with ordinary C control flow.
 *
 * The functions below deliberately combine nested blocks, loops, and labels so
 * that the compiler emits plain `br` and `br_if` instructions rather than only
 * select/if-result code.  The program is compiled with -O1 from meson so the
 * control flow survives optimisation.
 */

volatile int branch_seed = 7;

__attribute__((noinline)) static int choose_nested(int a, int b) {
    int r = 0;

    if (a > 0) {
        if (b > 0)
            r = a + b;
        else
            r = a - b;
    } else {
        r = b - a;
    }

    return r * 2 + 1;
}

__attribute__((noinline)) static int classify(int x) {
    if (x < 0)
        return 0;
    if (x < 10)
        return 1;
    if (x < 100)
        return 2;
    return 3;
}

__attribute__((noinline)) static int continue_sum(int n) {
    int s = 0;

    for (int i = 0; i < n; i++) {
        if (i & 1) {
            s += i;
            continue;
        }
        s += 2 * i;
    }

    return s;
}

__attribute__((noinline)) static int loop_sum(int n, int stop) {
    int s = 0;

    for (int i = 0; i < n; i++) {
        if (i == stop)
            continue;
        if (i > 20)
            break;

        int j = 0;
        while (j < i) {
            s += j;
            j++;
        }
        s += i;
    }

    return s;
}

int main(void) {
    const int a = branch_seed;
    const int b = branch_seed - 3;

    int r = choose_nested(a, b);

    r += classify(a);
    r += classify(a - 5);
    r += classify(a + 20);
    r += classify(a + 200);
    r += continue_sum(a & 15);
    r += loop_sum(a & 15, 4);

    return r & 0x7f;
}
