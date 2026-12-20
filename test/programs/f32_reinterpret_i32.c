/* Exercise f32.reinterpret_i32.  A runtime i32 bit pattern is reinterpreted as
 * float and passed through an indirect call whose callees ignore it. */

volatile int f32_reinterpret_bits = 0x3fc00000;
volatile int f32_reinterpret_sink;
volatile int f32_reinterpret_index = 0;

__attribute__((noinline)) float f32_reinterpret_from_bits(int bits) {
    union {
        int i;
        float f;
    } value;
    value.i = bits;
    return value.f;
}

__attribute__((noinline)) void f32_reinterpret_take1(float value) {
    (void)value;
    f32_reinterpret_sink = 1;
}

__attribute__((noinline)) void f32_reinterpret_take2(float value) {
    (void)value;
    f32_reinterpret_sink = 2;
}

typedef void (*f32_reinterpret_fn)(float);
static f32_reinterpret_fn f32_reinterpret_table[2] = {f32_reinterpret_take1,
                                                      f32_reinterpret_take2};

int main(void) {
    const float value = f32_reinterpret_from_bits(f32_reinterpret_bits);
    f32_reinterpret_table[f32_reinterpret_index & 1](value);
    return f32_reinterpret_sink;
}
