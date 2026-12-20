/* Exercise i32.trunc_sat_f64_u through an indirect call carrying an f64
 * argument.  The callees perform only the saturating conversion and an integer
 * store, avoiding other floating-point operations. */

volatile int i32_trunc_sat_u_sink;
volatile int i32_trunc_sat_u_index = 0;

__attribute__((noinline)) int i32_trunc_sat_u_take1(double value) {
    unsigned int converted = (unsigned int)value;
    i32_trunc_sat_u_sink = (int)converted;
    return i32_trunc_sat_u_sink;
}

__attribute__((noinline)) int i32_trunc_sat_u_take2(double value) {
    unsigned int converted = (unsigned int)value + 2;
    i32_trunc_sat_u_sink = (int)converted;
    return i32_trunc_sat_u_sink;
}

typedef int (*i32_trunc_sat_u_fn)(double);
static i32_trunc_sat_u_fn i32_trunc_sat_u_table[2] = {i32_trunc_sat_u_take1,
                                                      i32_trunc_sat_u_take2};

int main(void) {
    return i32_trunc_sat_u_table[i32_trunc_sat_u_index & 1](1.9) & 0xff;
}
