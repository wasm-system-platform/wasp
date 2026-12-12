/* Exercise f64.eq using f64 arguments passed through an indirect call. */

volatile int f64_equal_sink;
volatile int f64_equal_index = 0;

__attribute__((noinline)) int f64_equal_take1(double lhs, double rhs) {
    f64_equal_sink = lhs == rhs;
    return f64_equal_sink;
}

__attribute__((noinline)) int f64_equal_take2(double lhs, double rhs) {
    f64_equal_sink = (lhs == rhs) + 2;
    return f64_equal_sink;
}

typedef int (*f64_equal_fn)(double, double);
static f64_equal_fn f64_equal_table[2] = {f64_equal_take1, f64_equal_take2};

int main(void) {
    return f64_equal_table[f64_equal_index & 1](1.5, 1.5) & 0xff;
}
