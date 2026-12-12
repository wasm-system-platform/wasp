/* Exercise f32.convert_i32_u.  A runtime unsigned int is converted and passed
 * through an indirect call whose callees ignore it. */

volatile unsigned int f32_conv_u_seed = 7;
volatile int f32_conv_u_sink;
volatile int f32_conv_u_index = 0;

__attribute__((noinline)) void f32_conv_u_take1(float value) {
    (void)value;
    f32_conv_u_sink = 1;
}

__attribute__((noinline)) void f32_conv_u_take2(float value) {
    (void)value;
    f32_conv_u_sink = 2;
}

typedef void (*f32_conv_u_fn)(float);
static f32_conv_u_fn f32_conv_u_table[2] = {f32_conv_u_take1,
                                            f32_conv_u_take2};

int main(void) {
    const float converted = (float)f32_conv_u_seed;
    f32_conv_u_table[f32_conv_u_index & 1](converted);
    return f32_conv_u_sink;
}
