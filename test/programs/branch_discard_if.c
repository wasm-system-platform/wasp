/* KNOWN-FAILING REPRODUCER (registered in test/meson.build).
 *
 * A conditional branch whose taken path must drop an intermediate address
 * value.  Compiling the else-if ladder at -O1 keeps the address of
 * branch_discard_opt on the operand stack while testing the character, and the
 * no-match br_if exits the enclosing block with that address still live.
 *
 * Expected/native result: 5.  Current wasm-sp result: 0.  BranchIf::action2()
 * returns stack_pointer - 1 for the taken path instead of restoring the
 * stack pointer to the target block's height.
 *
 * It runs as part of the dedicated `C program branch reproducers` Meson test
 * and fails until the branch stack-pointer bug is fixed.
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
