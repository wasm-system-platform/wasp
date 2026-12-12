/* Exercise f32.convert_i32_s.  A runtime signed int is converted and passed
 * through an indirect call whose callees ignore it. */

volatile int f32_conv_s_seed = -7;
volatile int f32_conv_s_sink;
volatile int f32_conv_s_index = 0;

__attribute__((noinline)) void f32_conv_s_take1(float value) {
    (void)value;
    f32_conv_s_sink = 1;
}

__attribute__((noinline)) void f32_conv_s_take2(float value) {
    (void)value;
    f32_conv_s_sink = 2;
}

typedef void (*f32_conv_s_fn)(float);
static f32_conv_s_fn f32_conv_s_table[2] = {f32_conv_s_take1,
                                            f32_conv_s_take2};

int main(void) {
    const float converted = (float)f32_conv_s_seed;
    f32_conv_s_table[f32_conv_s_index & 1](converted);
    return f32_conv_s_sink;
}
