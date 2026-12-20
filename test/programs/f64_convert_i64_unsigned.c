/* Exercise f64.convert_i64_u.  A runtime unsigned i64 seed is converted and
 * passed through an indirect call whose callees ignore it. */

volatile unsigned long long f64_conv_u64_seed = 7;
volatile int f64_conv_u64_sink;
volatile int f64_conv_u64_index = 0;

__attribute__((noinline)) void f64_conv_u64_take1(double value) {
    (void)value;
    f64_conv_u64_sink = 1;
}

__attribute__((noinline)) void f64_conv_u64_take2(double value) {
    (void)value;
    f64_conv_u64_sink = 2;
}

typedef void (*f64_conv_u64_fn)(double);
static f64_conv_u64_fn f64_conv_u64_table[2] = {f64_conv_u64_take1,
                                                f64_conv_u64_take2};

int main(void) {
    const double converted = (double)f64_conv_u64_seed;
    f64_conv_u64_table[f64_conv_u64_index & 1](converted);
    return f64_conv_u64_sink;
}
