/* Exercise f64.div using f64 arguments, division, and the already supported
 * saturating conversion to observe the result. */

volatile int f64_div_sink;
volatile int f64_div_index = 0;

__attribute__((noinline)) int f64_div_take1(double lhs, double rhs) {
    f64_div_sink = (int)(lhs / rhs);
    return f64_div_sink;
}

__attribute__((noinline)) int f64_div_take2(double lhs, double rhs) {
    f64_div_sink = (int)(lhs / rhs) + 2;
    return f64_div_sink;
}

typedef int (*f64_div_fn)(double, double);
static f64_div_fn f64_div_table[2] = {f64_div_take1, f64_div_take2};

int main(void) {
    return f64_div_table[f64_div_index & 1](7.5, 2.5) & 0xff;
}
