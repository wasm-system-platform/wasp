/* Exercise i64.div_u with runtime unsigned i64 operands and narrow the result
 * to an integer return value. */

volatile unsigned long long i64_div_u_lhs = 20;
volatile unsigned long long i64_div_u_rhs = 3;

__attribute__((noinline)) static int i64_div_u(void) {
    return (int)(i64_div_u_lhs / i64_div_u_rhs);
}

int main(void) { return i64_div_u() & 0xff; }
