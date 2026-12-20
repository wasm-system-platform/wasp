/* Minimal end-to-end smoke test for the C test harness.
 *
 * A deliberately small Ackermann call keeps the generated WebAssembly free of
 * constant folding and exercises calls, branches, locals and integer
 * arithmetic that already have an action2() implementation.
 */
static int small_ack(int m, int n) {
    if (m == 0)
        return n + 1;
    if (n == 0)
        return small_ack(m - 1, 1);
    return small_ack(m - 1, small_ack(m, n - 1));
}

int main(void) { return small_ack(2, 3); }
