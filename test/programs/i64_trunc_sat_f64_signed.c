/* Exercise i64.trunc_sat_f64_s.  The conversion result is narrowed with
 * i32.wrap_i64 so the test does not need i64 memory stores. */

volatile int i64_trunc_sat_sink;
volatile int i64_trunc_sat_index = 0;

__attribute__((noinline)) int i64_trunc_sat_take1(double value) {
    long long converted = (long long)value;
    i64_trunc_sat_sink = (int)converted;
    return i64_trunc_sat_sink;
}

__attribute__((noinline)) int i64_trunc_sat_take2(double value) {
    long long converted = (long long)value + 2;
    i64_trunc_sat_sink = (int)converted;
    return i64_trunc_sat_sink;
}

typedef int (*i64_trunc_sat_fn)(double);
static i64_trunc_sat_fn i64_trunc_sat_table[2] = {i64_trunc_sat_take1,
                                                  i64_trunc_sat_take2};

int main(void) {
    return i64_trunc_sat_table[i64_trunc_sat_index & 1](1.9) & 0xff;
}
