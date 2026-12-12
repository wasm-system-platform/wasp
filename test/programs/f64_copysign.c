/* Exercise f64.copysign in a noinline helper; the result is passed through an
 * indirect call whose callees ignore it. */

volatile int f64_copysign_sink;
volatile int f64_copysign_index = 0;

__attribute__((noinline)) double f64_copysign_value(double magnitude,
                                                    double sign) {
    return __builtin_copysign(magnitude, sign);
}

__attribute__((noinline)) void f64_copysign_take1(double value) {
    (void)value;
    f64_copysign_sink = 1;
}

__attribute__((noinline)) void f64_copysign_take2(double value) {
    (void)value;
    f64_copysign_sink = 2;
}

typedef void (*f64_copysign_fn)(double);
static f64_copysign_fn f64_copysign_table[2] = {f64_copysign_take1,
                                                f64_copysign_take2};

int main(void) {
    const double value = f64_copysign_value(1.5, -2.0);
    f64_copysign_table[f64_copysign_index & 1](value);
    return f64_copysign_sink;
}
