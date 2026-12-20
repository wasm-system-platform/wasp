/* Exercise f64.le using f64 arguments passed through an indirect call. */

volatile int f64_le_sink;
volatile int f64_le_index = 0;

__attribute__((noinline)) int f64_le_take1(double lhs, double rhs) {
    f64_le_sink = lhs <= rhs;
    return f64_le_sink;
}

__attribute__((noinline)) int f64_le_take2(double lhs, double rhs) {
    f64_le_sink = (lhs <= rhs) + 2;
    return f64_le_sink;
}

typedef int (*f64_le_fn)(double, double);
static f64_le_fn f64_le_table[2] = {f64_le_take1, f64_le_take2};

int main(void) { return f64_le_table[f64_le_index & 1](1.5, 1.5) & 0xff; }
