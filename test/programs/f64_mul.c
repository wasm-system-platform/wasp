/* Exercise f64.mul using only f64 constants, multiplication, and the already
 * supported saturating conversion to observe the result. */

volatile int f64_mul_sink;
volatile int f64_mul_index = 0;

__attribute__((noinline)) int f64_mul_take1(double lhs, double rhs) {
    f64_mul_sink = (int)(lhs * rhs);
    return f64_mul_sink;
}

__attribute__((noinline)) int f64_mul_take2(double lhs, double rhs) {
    f64_mul_sink = (int)(lhs * rhs) + 2;
    return f64_mul_sink;
}

typedef int (*f64_mul_fn)(double, double);
static f64_mul_fn f64_mul_table[2] = {f64_mul_take1, f64_mul_take2};

int main(void) {
    return f64_mul_table[f64_mul_index & 1](1.5, 2.0) & 0xff;
}
