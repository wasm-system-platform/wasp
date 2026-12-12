/* Exercise f64.convert_i32_u.  The unsigned seed is loaded at runtime, and the
 * converted double is passed through an indirect call whose callees ignore it,
 * so no other floating-point operation is required. */

volatile unsigned int f64_conv_u_seed = 7;
volatile int f64_conv_u_sink;
volatile int f64_conv_u_index = 0;

__attribute__((noinline)) void f64_conv_u_take1(double value) {
    (void)value;
    f64_conv_u_sink = 1;
}

__attribute__((noinline)) void f64_conv_u_take2(double value) {
    (void)value;
    f64_conv_u_sink = 2;
}

typedef void (*f64_conv_u_fn)(double);
static f64_conv_u_fn f64_conv_u_table[2] = {f64_conv_u_take1,
                                            f64_conv_u_take2};

int main(void) {
    const double converted = (double)f64_conv_u_seed;
    f64_conv_u_table[f64_conv_u_index & 1](converted);
    return f64_conv_u_sink;
}
