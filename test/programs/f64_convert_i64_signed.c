/* Exercise f64.convert_i64_s.  A runtime i64 seed is converted and passed
 * through an indirect call whose callees ignore it. */

volatile long long f64_conv_i64_seed = -7;
volatile int f64_conv_i64_sink;
volatile int f64_conv_i64_index = 0;

__attribute__((noinline)) void f64_conv_i64_take1(double value) {
    (void)value;
    f64_conv_i64_sink = 1;
}

__attribute__((noinline)) void f64_conv_i64_take2(double value) {
    (void)value;
    f64_conv_i64_sink = 2;
}

typedef void (*f64_conv_i64_fn)(double);
static f64_conv_i64_fn f64_conv_i64_table[2] = {f64_conv_i64_take1,
                                                f64_conv_i64_take2};

int main(void) {
    const double converted = (double)f64_conv_i64_seed;
    f64_conv_i64_table[f64_conv_i64_index & 1](converted);
    return f64_conv_i64_sink;
}
