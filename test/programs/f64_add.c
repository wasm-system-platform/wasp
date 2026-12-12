/* Exercise f64.add using f64 arguments, addition, and the already supported
 * saturating conversion to observe the result. */

volatile int f64_add_sink;
volatile int f64_add_index = 0;

__attribute__((noinline)) int f64_add_take1(double lhs, double rhs) {
    f64_add_sink = (int)(lhs + rhs);
    return f64_add_sink;
}

__attribute__((noinline)) int f64_add_take2(double lhs, double rhs) {
    f64_add_sink = (int)(lhs + rhs) + 2;
    return f64_add_sink;
}

typedef int (*f64_add_fn)(double, double);
static f64_add_fn f64_add_table[2] = {f64_add_take1, f64_add_take2};

int main(void) {
    return f64_add_table[f64_add_index & 1](1.5, 2.0) & 0xff;
}
