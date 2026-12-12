/* Regression test for taken br_if stack-pointer normalization.
 *
 * A conditional branch whose taken path must drop an intermediate address
 * value.  Compiling the else-if ladder at -O1 keeps the address of
 * branch_discard_opt on the operand stack while testing the character, and the
 * no-match br_if exits the enclosing block with that address still live.
 *
 * Before the fix BranchIf::action2() returned stack_pointer - 1 for the taken
 * path, leaving the address behind and producing 0 instead of the native
 * result 5.
 */
volatile int branch_discard_input = 'x';
volatile int branch_discard_opt = 5;

__attribute__((noinline)) static int update(void) {
    char c = branch_discard_input;
    if (c == '9')
        branch_discard_opt |= 0x21;
    else if (c == 'o')
        branch_discard_opt |= 0x20;
    return branch_discard_opt;
}

int main(void) { return update() & 0xff; }
