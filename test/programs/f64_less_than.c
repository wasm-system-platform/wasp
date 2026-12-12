/* Exercise f64.lt using f64 arguments passed through an indirect call. */

volatile int f64_lt_sink;
volatile int f64_lt_index = 0;

__attribute__((noinline)) int f64_lt_take1(double lhs, double rhs) {
    f64_lt_sink = lhs < rhs;
    return f64_lt_sink;
}

__attribute__((noinline)) int f64_lt_take2(double lhs, double rhs) {
    f64_lt_sink = (lhs < rhs) + 2;
    return f64_lt_sink;
}

typedef int (*f64_lt_fn)(double, double);
static f64_lt_fn f64_lt_table[2] = {f64_lt_take1, f64_lt_take2};

int main(void) { return f64_lt_table[f64_lt_index & 1](1.5, 2.5) & 0xff; }
