/* Exercise f32.const without relying on floating-point memory, comparisons,
 * conversions, or arithmetic.  The indirect call forces the f32 argument to be
 * materialized with a real f32.const; both callees ignore it. */

volatile int f32_const_sink;
volatile int f32_const_index = 0;

__attribute__((noinline)) void f32_const_take1(float value) {
    (void)value;
    f32_const_sink = 1;
}

__attribute__((noinline)) void f32_const_take2(float value) {
    (void)value;
    f32_const_sink = 2;
}

typedef void (*f32_const_fn)(float);
static f32_const_fn f32_const_table[2] = {f32_const_take1, f32_const_take2};

int main(void) {
    f32_const_table[f32_const_index & 1](1.5f);
    return f32_const_sink;
}
