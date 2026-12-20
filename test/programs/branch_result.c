/* Branches carrying block results.
 *
 * The ternary chain makes clang push the destination address before entering
 * a result-producing block, then either branch or fall through with the result
 * value.  At -O1 this exercises a block with a result, a taken br_if and a br
 * that both carry that result while the destination address stays live below
 * it.
 */

volatile int branch_result_in;
volatile int branch_result_opt = 5;

__attribute__((noinline)) static int update(void) {
    char c = branch_result_in;

    branch_result_opt = (c == '9')   ? (branch_result_opt | 0x21)
                        : (c == 'o') ? (branch_result_opt | 0x20)
                                     : branch_result_opt;

    return branch_result_opt;
}

int main(void) { return update() & 0xff; }
