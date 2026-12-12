/* Exercise f64.convert_i32_s.  The signed seed is loaded at runtime and the
 * converted double is passed through an indirect call whose callees ignore it,
 * keeping the test independent of other floating-point operations. */

volatile int f64_conv_s_seed = -7;
volatile int f64_conv_s_sink;
volatile int f64_conv_s_index = 0;

__attribute__((noinline)) void f64_conv_s_take1(double value) {
    (void)value;
    f64_conv_s_sink = 1;
}

__attribute__((noinline)) void f64_conv_s_take2(double value) {
    (void)value;
    f64_conv_s_sink = 2;
}

typedef void (*f64_conv_s_fn)(double);
static f64_conv_s_fn f64_conv_s_table[2] = {f64_conv_s_take1,
                                            f64_conv_s_take2};

int main(void) {
    const double converted = (double)f64_conv_s_seed;
    f64_conv_s_table[f64_conv_s_index & 1](converted);
    return f64_conv_s_sink;
}
