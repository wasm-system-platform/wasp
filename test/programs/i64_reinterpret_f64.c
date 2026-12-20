/* Exercise i64.reinterpret_f64.  An f64 argument is reinterpreted as i64 and
 * narrowed with i32.wrap_i64. */

volatile int i64_reinterpret_sink;
volatile int i64_reinterpret_index = 0;

__attribute__((noinline)) int i64_reinterpret_take1(double value) {
    union {
        double d;
        unsigned long long u;
    } bits;
    bits.d = value;
    i64_reinterpret_sink = (int)bits.u;
    return i64_reinterpret_sink;
}

__attribute__((noinline)) int i64_reinterpret_take2(double value) {
    union {
        double d;
        unsigned long long u;
    } bits;
    bits.d = value;
    i64_reinterpret_sink = (int)bits.u + 2;
    return i64_reinterpret_sink;
}

typedef int (*i64_reinterpret_fn)(double);
static i64_reinterpret_fn i64_reinterpret_table[2] = {i64_reinterpret_take1,
                                                      i64_reinterpret_take2};

int main(void) {
    return i64_reinterpret_table[i64_reinterpret_index & 1](1.5) & 0xff;
}
