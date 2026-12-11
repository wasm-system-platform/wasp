/* Regression coverage for void function calls.
 *
 * The caller keeps a live local across the call.  A void callee must only
 * consume its own frame; it must not write a return value over the caller's
 * last local.  The indirect call is made through a volatile function pointer
 * so that the compiler emits a WebAssembly `call_indirect`.
 */
static volatile int input = 100;
static int global_total;

__attribute__((noinline)) static void add_direct(void) {
    volatile int local = 7;
    global_total += local;
}

__attribute__((noinline)) static void add_indirect(void) {
    volatile int local = 11;
    global_total += local;
}

typedef void (*void_fn)(void);
static void_fn volatile indirect_fn = add_indirect;

__attribute__((noinline)) static int direct_case(void) {
    int keep = input;
    add_direct();
    return keep + global_total;
}

__attribute__((noinline)) static int indirect_case(void) {
    int keep = input;
    indirect_fn();
    return keep + global_total;
}

int main(void) {
    global_total = 0;
    int direct = direct_case();

    global_total = 0;
    int indirect = indirect_case();

    return direct + indirect;
}
