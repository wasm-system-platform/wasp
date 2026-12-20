/* Conditional branch whose condition is evaluated with an intermediate value
 * below it on the operand stack.
 *
 * This is the same shape as the else-if ladder in busybox lzop_main(): the
 * address of the destination is pushed before the character test, so the
 * not-taken br_if must consume only the condition and leave the address live
 * for the following i32.store.  It is compiled at -O1 so clang emits the
 * block/if/br_if structure instead of a select.
 */

volatile int discard_input = 'o';
volatile int discard_opt = 5;

__attribute__((noinline)) static int update(void) {
    char c = discard_input;

    if (c == '9')
        discard_opt |= 0x21;
    else if (c == 'o')
        discard_opt |= 0x20;

    return discard_opt;
}

int main(void) { return update() & 0xff; }
