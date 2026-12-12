/* KNOWN-FAILING REPRODUCER (registered in test/meson.build).
 *
 * Minimal reproducer derived from busybox check_signature16: the short-circuit
 * magic check makes the compiler emit an unconditional br out of a nested if
 * while a result value is live on the operand stack.  Loading this module trips
 * the Builder assertion:
 *
 *   expected height=0; actual height=1
 *   builder.cpp: CollectorBase::do_finish():
 *   Assertion `target_height_ == stack_height_ || ends_with_terminator' failed.
 *
 * It runs as part of the dedicated `C program branch reproducers` Meson test
 * and aborts until unconditional branches are treated as block terminators.
 */
struct state {
    int src_fd;
    unsigned char pad[4];
    int signature_skipped;
};

volatile unsigned char probe_input[4];
volatile int probe_sink;

__attribute__((noinline)) int probe_read(int fd, void *buf, int n) {
    unsigned char *p = buf;
    (void)fd;
    for (int i = 0; i < n; i++)
        p[i] = probe_input[i];
    return n;
}

__attribute__((noinline)) void probe_error(void) { probe_sink = probe_input[3]; }

__attribute__((noinline)) int probe_signature(struct state *xstate,
                                               unsigned magic16) {
    if (!xstate->signature_skipped) {
        unsigned short magic2;
        if (probe_read(xstate->src_fd, &magic2, 2) != 2 ||
            magic2 != magic16) {
            probe_error();
            return -1;
        }
        xstate->signature_skipped = 2;
    }
    return 0;
}

int main(void) {
    struct state s = {0, {0}, 0};
    int r = probe_signature(&s, 0x1f8b);
    probe_sink = s.signature_skipped;
    return r == 0 ? 0 : 1;
}
