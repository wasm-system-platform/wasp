/* Exercise f64.const without relying on floating-point loads, comparisons,
 * conversions, or arithmetic.  The indirect call forces the f64 argument to be
 * materialized with a real f64.const; both callees ignore it and only record a
 * side effect, so the rest of the test uses integer operations. */

volatile int f64_const_sink;
volatile int f64_const_index = 0;

__attribute__((noinline)) void f64_const_take1(double value) {
    (void)value;
    f64_const_sink = 1;
}

__attribute__((noinline)) void f64_const_take2(double value) {
    (void)value;
    f64_const_sink = 2;
}

typedef void (*f64_const_fn)(double);
static f64_const_fn f64_const_table[2] = {f64_const_take1, f64_const_take2};

int main(void) {
    f64_const_table[f64_const_index & 1](1.1);
    return f64_const_sink;
}
