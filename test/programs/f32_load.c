/* Exercise f32.load.  The volatile float lives in the data segment, and the
 * loaded value is passed through an indirect call whose callees ignore it. */

volatile float f32_load_slot = 1.5f;
volatile int f32_load_sink;
volatile int f32_load_index = 0;

__attribute__((noinline)) void f32_load_take1(float value) {
    (void)value;
    f32_load_sink = 1;
}

__attribute__((noinline)) void f32_load_take2(float value) {
    (void)value;
    f32_load_sink = 2;
}

typedef void (*f32_load_fn)(float);
static f32_load_fn f32_load_table[2] = {f32_load_take1, f32_load_take2};

int main(void) {
    f32_load_table[f32_load_index & 1](f32_load_slot);
    return f32_load_sink;
}
