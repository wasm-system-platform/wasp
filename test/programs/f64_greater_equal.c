/* Exercise f64.ge using f64 arguments passed through an indirect call. */

volatile int f64_ge_sink;
volatile int f64_ge_index = 0;

__attribute__((noinline)) int f64_ge_take1(double lhs, double rhs) {
    f64_ge_sink = lhs >= rhs;
    return f64_ge_sink;
}

__attribute__((noinline)) int f64_ge_take2(double lhs, double rhs) {
    f64_ge_sink = (lhs >= rhs) + 2;
    return f64_ge_sink;
}

typedef int (*f64_ge_fn)(double, double);
static f64_ge_fn f64_ge_table[2] = {f64_ge_take1, f64_ge_take2};

int main(void) { return f64_ge_table[f64_ge_index & 1](2.5, 2.5) & 0xff; }
