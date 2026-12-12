/* Exercise i32.reinterpret_f32.  An f32 argument is reinterpreted as i32. */

volatile int i32_reinterpret_sink;
volatile int i32_reinterpret_index = 0;

__attribute__((noinline)) int i32_reinterpret_take1(float value) {
    union {
        float f;
        unsigned int u;
    } bits;
    bits.f = value;
    i32_reinterpret_sink = (int)bits.u;
    return i32_reinterpret_sink;
}

__attribute__((noinline)) int i32_reinterpret_take2(float value) {
    union {
        float f;
        unsigned int u;
    } bits;
    bits.f = value;
    i32_reinterpret_sink = (int)bits.u + 2;
    return i32_reinterpret_sink;
}

typedef int (*i32_reinterpret_fn)(float);
static i32_reinterpret_fn i32_reinterpret_table[2] = {i32_reinterpret_take1,
                                                      i32_reinterpret_take2};

int main(void) {
    return i32_reinterpret_table[i32_reinterpret_index & 1](1.5f) & 0xff;
}
