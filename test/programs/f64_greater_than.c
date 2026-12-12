/* Exercise f64.gt using f64 arguments passed through an indirect call. */

volatile int f64_gt_sink;
volatile int f64_gt_index = 0;

__attribute__((noinline)) int f64_gt_take1(double lhs, double rhs) {
    f64_gt_sink = lhs > rhs;
    return f64_gt_sink;
}

__attribute__((noinline)) int f64_gt_take2(double lhs, double rhs) {
    f64_gt_sink = (lhs > rhs) + 2;
    return f64_gt_sink;
}

typedef int (*f64_gt_fn)(double, double);
static f64_gt_fn f64_gt_table[2] = {f64_gt_take1, f64_gt_take2};

int main(void) { return f64_gt_table[f64_gt_index & 1](2.5, 1.5) & 0xff; }
