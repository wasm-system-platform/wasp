/* Exercise f64.promote_f32.  The float is loaded from the data segment and the
 * promoted double is passed through an indirect call whose callees ignore it.
 */

volatile float f64_promote_slot = 1.5f;
volatile int f64_promote_sink;
volatile int f64_promote_index = 0;

__attribute__((noinline)) void f64_promote_take1(double value) {
    (void)value;
    f64_promote_sink = 1;
}

__attribute__((noinline)) void f64_promote_take2(double value) {
    (void)value;
    f64_promote_sink = 2;
}

typedef void (*f64_promote_fn)(double);
static f64_promote_fn f64_promote_table[2] = {f64_promote_take1,
                                              f64_promote_take2};

int main(void) {
    f64_promote_table[f64_promote_index & 1]((double)f64_promote_slot);
    return f64_promote_sink;
}
