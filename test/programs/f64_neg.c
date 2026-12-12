/* Exercise f64.neg using only an f64 argument, negation, and the already
 * supported saturating conversion to observe the result. */

volatile int f64_neg_sink;
volatile int f64_neg_index = 0;

__attribute__((noinline)) int f64_neg_take1(double value) {
    f64_neg_sink = (int)(-value);
    return f64_neg_sink;
}

__attribute__((noinline)) int f64_neg_take2(double value) {
    f64_neg_sink = (int)(-value) + 2;
    return f64_neg_sink;
}

typedef int (*f64_neg_fn)(double);
static f64_neg_fn f64_neg_table[2] = {f64_neg_take1, f64_neg_take2};

int main(void) {
    return f64_neg_table[f64_neg_index & 1](1.5) & 0xff;
}
