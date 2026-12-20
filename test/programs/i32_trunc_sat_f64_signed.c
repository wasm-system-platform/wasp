/* Exercise i32.trunc_sat_f64_s through an indirect call carrying an f64
 * argument.  The callees perform only the saturating conversion and an integer
 * store, avoiding other floating-point operations. */

volatile int i32_trunc_sat_sink;
volatile int i32_trunc_sat_index = 0;

__attribute__((noinline)) int i32_trunc_sat_take1(double value) {
    i32_trunc_sat_sink = (int)value;
    return i32_trunc_sat_sink;
}

__attribute__((noinline)) int i32_trunc_sat_take2(double value) {
    i32_trunc_sat_sink = (int)value + 2;
    return i32_trunc_sat_sink;
}

typedef int (*i32_trunc_sat_fn)(double);
static i32_trunc_sat_fn i32_trunc_sat_table[2] = {i32_trunc_sat_take1,
                                                  i32_trunc_sat_take2};

int main(void) {
    return i32_trunc_sat_table[i32_trunc_sat_index & 1](1.9) & 0xff;
}
