/* Process module exercising the checkpoint env.save/env.restore ABI.
 *
 * The test implements setjmp/longjmp and sigsetjmp/siglongjmp semantics on top
 * of the real WASP ABI, checks nested restoration, repeated save/restore
 * cycles, volatile locals, longjmp(value == 0), simulated signal-mask
 * preservation, and a signal delivered before a checkpoint restoration.
 */
#include <stdint.h>

#define ENV_SIZE 65536u
#define TEST_SIGNAL_SYSCALL 91

#define RESULT_ADDR 0x100000u
#define BASIC_ADDR 0x100004u
#define REPEAT_ADDR 0x100008u
#define NESTED_ADDR 0x10000Cu
#define SIG1_VALUE_ADDR 0x100010u
#define SIG1_MASK_ADDR 0x100014u
#define SIG0_VALUE_ADDR 0x100018u
#define SIG0_MASK_ADDR 0x10001Cu
#define SIGNAL_ADDR 0x100020u
#define COMBO_VALUE_ADDR 0x100024u
#define COMBO_MASK_ADDR 0x100028u
#define DONE_ADDR 0x10002Cu

#define DONE_MARKER 0xC0DEF00Du

int wasp_sys_call(int nr, int a0, int a1, int a2, int a3, int a4, int a5)
    __attribute__((import_module("sys"), import_name("call")));
int wasp_env_save(void* env, unsigned long env_size)
    __attribute__((import_module("env"), import_name("save")));
int wasp_env_restore(void* env, unsigned long env_size)
    __attribute__((import_module("env"), import_name("restore")));

static unsigned char envs[4][ENV_SIZE] __attribute__((aligned(16)));
static volatile int jump_value;
static volatile uint32_t saved_masks[4];
static volatile uint32_t signal_mask;
static volatile uint32_t signal_count;

static void store_u32(uint32_t addr, uint32_t value) {
    *(volatile uint32_t*)addr = value;
}

static void record_error(uint32_t code) {
    if (*(volatile uint32_t*)RESULT_ADDR == 0)
        store_u32(RESULT_ADDR, code);
}

static void table_anchor(int unused) { (void)unused; }
static void (*volatile table_anchor_ptr)(int) = table_anchor;

void checkpoint_signal_handler(int signum)
    __attribute__((export_name("checkpoint_signal_handler")));
void checkpoint_signal_handler(int signum) {
    if (signum == 13) {
        signal_count++;
        signal_mask = 0x2222u;
    }
}

static __attribute__((noinline)) int test_setjmp(int env_idx) {
    jump_value = 0;
    const int rc = wasp_env_save(envs[env_idx], ENV_SIZE);
    if (rc != 0)
        return rc + 1000;
    return jump_value;
}

static __attribute__((noinline, noreturn)) void test_longjmp(int env_idx,
                                                             int val) {
    jump_value = val == 0 ? 1 : val;
    (void)wasp_env_restore(envs[env_idx], ENV_SIZE);
    __builtin_unreachable();
}

static __attribute__((noinline)) int test_sigsetjmp(int env_idx, int savesigs) {
    jump_value = 0;
    const int rc = wasp_env_save(envs[env_idx], ENV_SIZE);
    if (rc != 0)
        return rc + 2000;

    const int ret = jump_value;
    if (!savesigs)
        return ret;

    if (ret == 0)
        saved_masks[env_idx] = signal_mask;
    else
        signal_mask = saved_masks[env_idx];

    return ret;
}

static __attribute__((noinline, noreturn)) void
test_siglongjmp(int env_idx, int val, uint32_t mask_change) {
    signal_mask = mask_change;
    jump_value = val == 0 ? 1 : val;
    (void)wasp_env_restore(envs[env_idx], ENV_SIZE);
    __builtin_unreachable();
}

static __attribute__((noinline)) int run_basic(int env_idx, int longjmp_val,
                                               int expected) {
    volatile int guard = 0x11112222;
    int r = test_setjmp(env_idx);
    if (r == 0)
        test_longjmp(env_idx, longjmp_val);

    return (r == expected && guard == 0x11112222) ? r : -1;
}

static __attribute__((noinline)) int run_repeated(int env_idx) {
    volatile int sum = 0;
    for (volatile int i = 0; i < 4; i++) {
        int r = test_setjmp(env_idx);
        if (r == 0)
            test_longjmp(env_idx, i + 10);
        sum += r;
    }
    return sum;
}

static __attribute__((noinline, noreturn)) void nested_longjmp(int env_idx,
                                                               int val) {
    volatile int inner_guard = 0x33334444;
    if (inner_guard != 0x33334444)
        record_error(40);
    test_longjmp(env_idx, val);
}

static __attribute__((noinline)) int nested_level(int env_idx, int val,
                                                  int depth) {
    volatile int level_guard = 0x4000 + depth;
    if (depth == 0)
        nested_longjmp(env_idx, val);

    int r = nested_level(env_idx, val, depth - 1);
    return r + level_guard;
}

static __attribute__((noinline)) int run_nested(int env_idx, int val) {
    volatile int outer_guard = 0x55AA55AA;
    int r = test_setjmp(env_idx);
    if (r == 0)
        (void)nested_level(env_idx, val, 4);

    return (r == val && outer_guard == 0x55AA55AA) ? r : -1;
}

static __attribute__((noinline)) int
run_sigsetjmp(int env_idx, int savesigs, int val, uint32_t before_mask,
              uint32_t during_mask, uint32_t* mask_out) {
    signal_mask = before_mask;
    int r = test_sigsetjmp(env_idx, savesigs);
    if (r == 0)
        test_siglongjmp(env_idx, val, during_mask);
    *mask_out = signal_mask;
    return r;
}

void _start(void) __attribute__((export_name("_start")));
void _start(void) {
    store_u32(RESULT_ADDR, 0);

    /* Basic setjmp/longjmp including longjmp(env, 0) -> 1. */
    const int basic = run_basic(0, 17, 17);
    store_u32(BASIC_ADDR, (uint32_t)basic);
    if (basic != 17)
        record_error(1);

    const int zero_val = run_basic(0, 0, 1);
    if (zero_val != 1)
        record_error(2);

    /* Repeated checkpoints reusing the same buffer. */
    const int repeated = run_repeated(0);
    store_u32(REPEAT_ADDR, (uint32_t)repeated);
    if (repeated != 46)
        record_error(3);

    /* Restoration through nested calls. */
    const int nested = run_nested(0, 29);
    store_u32(NESTED_ADDR, (uint32_t)nested);
    if (nested != 29)
        record_error(4);

    /* sigsetjmp/siglongjmp with savesigs=1 restores the saved mask. */
    uint32_t mask1 = 0;
    const int sig1 = run_sigsetjmp(1, 1, 31, 0x1111u, 0x3333u, &mask1);
    store_u32(SIG1_VALUE_ADDR, (uint32_t)sig1);
    store_u32(SIG1_MASK_ADDR, mask1);
    if (sig1 != 31 || mask1 != 0x1111u)
        record_error(5);

    /* savesigs=0 does not restore the mask. */
    uint32_t mask0 = 0;
    const int sig0 = run_sigsetjmp(2, 0, 32, 0x4444u, 0x5555u, &mask0);
    store_u32(SIG0_VALUE_ADDR, (uint32_t)sig0);
    store_u32(SIG0_MASK_ADDR, mask0);
    if (sig0 != 32 || mask0 != 0x5555u)
        record_error(6);

    /* Combine a real signal delivery with checkpoint restoration. */
    table_anchor_ptr(0);
    signal_count = 0;
    signal_mask = 0x1111u;
    const int handler_idx = (int)(uintptr_t)&checkpoint_signal_handler;

    const int combo_r = test_sigsetjmp(3, 1);
    if (combo_r == 0) {
        const int sys_ret =
            wasp_sys_call(TEST_SIGNAL_SYSCALL, handler_idx, 13, 0, 0, 0, 0);
        if (sys_ret != 0 || signal_count != 1) {
            record_error(7);
            store_u32(DONE_ADDR, DONE_MARKER);
            return;
        }
        if (signal_mask != 0x2222u)
            record_error(8);
        test_longjmp(3, 33);
    }

    store_u32(COMBO_VALUE_ADDR, (uint32_t)combo_r);
    store_u32(COMBO_MASK_ADDR, signal_mask);
    if (combo_r != 33 || signal_mask != 0x1111u)
        record_error(9);

    store_u32(SIGNAL_ADDR, signal_count);
    store_u32(DONE_ADDR, DONE_MARKER);
}
