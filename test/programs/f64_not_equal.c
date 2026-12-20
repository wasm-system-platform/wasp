/* Exercise f64.ne using f64 arguments passed through an indirect call. */

volatile int f64_ne_sink;
volatile int f64_ne_index = 0;

__attribute__((noinline)) int f64_ne_take1(double lhs, double rhs) {
    f64_ne_sink = lhs != rhs;
    return f64_ne_sink;
}

__attribute__((noinline)) int f64_ne_take2(double lhs, double rhs) {
    f64_ne_sink = (lhs != rhs) + 2;
    return f64_ne_sink;
}

typedef int (*f64_ne_fn)(double, double);
static f64_ne_fn f64_ne_table[2] = {f64_ne_take1, f64_ne_take2};

int main(void) { return f64_ne_table[f64_ne_index & 1](1.5, 2.5) & 0xff; }
