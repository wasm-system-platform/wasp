/* Exercise f64.reinterpret_i64.  A runtime i64 parameter is reinterpreted as a
 * double inside a noinline helper, then passed through an indirect call whose
 * callees ignore it. */

volatile unsigned long long f64_reinterpret_bits = 0x3ff8000000000000ull;
volatile int f64_reinterpret_sink;
volatile int f64_reinterpret_index = 0;

__attribute__((noinline)) double
f64_reinterpret_from_bits(unsigned long long bits) {
    union {
        unsigned long long u;
        double d;
    } value;
    value.u = bits;
    return value.d;
}

__attribute__((noinline)) void f64_reinterpret_take1(double value) {
    (void)value;
    f64_reinterpret_sink = 1;
}

__attribute__((noinline)) void f64_reinterpret_take2(double value) {
    (void)value;
    f64_reinterpret_sink = 2;
}

typedef void (*f64_reinterpret_fn)(double);
static f64_reinterpret_fn f64_reinterpret_table[2] = {f64_reinterpret_take1,
                                                      f64_reinterpret_take2};

int main(void) {
    const double value = f64_reinterpret_from_bits(f64_reinterpret_bits);
    f64_reinterpret_table[f64_reinterpret_index & 1](value);
    return f64_reinterpret_sink;
}
