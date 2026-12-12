/* Exercise f64.sub using f64 arguments, subtraction, and the already supported
 * saturating conversion to observe the result. */

volatile int f64_sub_sink;
volatile int f64_sub_index = 0;

__attribute__((noinline)) int f64_sub_take1(double lhs, double rhs) {
    f64_sub_sink = (int)(lhs - rhs);
    return f64_sub_sink;
}

__attribute__((noinline)) int f64_sub_take2(double lhs, double rhs) {
    f64_sub_sink = (int)(lhs - rhs) + 2;
    return f64_sub_sink;
}

typedef int (*f64_sub_fn)(double, double);
static f64_sub_fn f64_sub_table[2] = {f64_sub_take1, f64_sub_take2};

int main(void) {
    return f64_sub_table[f64_sub_index & 1](4.0, 1.5) & 0xff;
}
