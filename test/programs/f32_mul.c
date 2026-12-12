/* Exercise f32.mul in a noinline helper.  The product is passed to an indirect
 * call whose callees ignore it, keeping the rest of the program independent of
 * other floating-point operations. */

volatile int f32_mul_sink;
volatile int f32_mul_index = 0;

__attribute__((noinline)) float f32_mul_product(float lhs, float rhs) {
    return lhs * rhs;
}

__attribute__((noinline)) void f32_mul_take1(float value) {
    (void)value;
    f32_mul_sink = 1;
}

__attribute__((noinline)) void f32_mul_take2(float value) {
    (void)value;
    f32_mul_sink = 2;
}

typedef void (*f32_mul_fn)(float);
static f32_mul_fn f32_mul_table[2] = {f32_mul_take1, f32_mul_take2};

int main(void) {
    const float product = f32_mul_product(1.5f, 2.0f);
    f32_mul_table[f32_mul_index & 1](product);
    return f32_mul_sink;
}
