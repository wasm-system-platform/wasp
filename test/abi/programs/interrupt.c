/* ABI regression test for the WASP interrupt handler.
 *
 * The module uses the real WASP timer device, configures a periodic timer,
 * exports a compatible interrupt_handler, and verifies that a timer interrupt
 * is delivered and that execution resumes with its stack frame intact.
 */
#include <stdbool.h>
#include <stdint.h>

#define TIMER_CMD_START 256
#define TIMER_CMD_STOP 257
#define TIMER_CMD_SET 258
#define TIMER_CMD_GET_TIME 259

#define TIMER_INTERVAL_NS 1000000u
#define TIMER_PORT_LIMIT 8

struct device_info {
    uint32_t vendor_id;
    uint32_t device_id;
    uint32_t revision;
    uint32_t flags;
} __attribute__((packed));

struct timer_set_cmd {
    int32_t result;
    uint64_t timeout_ns;
    uint32_t repeat_count;
} __attribute__((packed));

int wasp_device_io(int port, int cmd, void* buffer, unsigned int size)
    __attribute__((import_module("device"), import_name("io")));
int wasp_irq_enable(void)
    __attribute__((import_module("interrupt"), import_name("enable")));

static volatile int timer_port = -1;
static volatile int irq_count;
static volatile int handler_pid;
static volatile int handler_vec;
static volatile int interrupt_failed;
static volatile int timer_running;
static volatile int test_result;

int sys_call_handler(int pid, int nr, int a0, int a1, int a2, int a3, int a4,
                     int a5) __attribute__((export_name("sys_call_handler")));
int sys_call_handler(int pid, int nr, int a0, int a1, int a2, int a3, int a4,
                     int a5) {
    (void)pid;
    (void)nr;
    (void)a0;
    (void)a1;
    (void)a2;
    (void)a3;
    (void)a4;
    (void)a5;
    return 0;
}

void page_fault_handler(int pid, unsigned long fault_addr, bool is_write)
    __attribute__((export_name("page_fault_handler")));
void page_fault_handler(int pid, unsigned long fault_addr, bool is_write) {
    (void)pid;
    (void)fault_addr;
    (void)is_write;
}

void interrupt_handler(int pid, int vec)
    __attribute__((export_name("interrupt_handler")));
void interrupt_handler(int pid, int vec) {
    handler_pid = pid;
    handler_vec = vec;
    irq_count++;

    if (pid != -1 || vec != timer_port)
        interrupt_failed = 1;

    if (timer_running) {
        int32_t result = -1;
        wasp_device_io(timer_port, TIMER_CMD_STOP, &result, sizeof(result));
        timer_running = 0;
    }
}

static int find_timer(void) {
    struct device_info info;

    for (int port = 0; port < TIMER_PORT_LIMIT; port++) {
        info.vendor_id = 0;
        info.device_id = 0;
        info.revision = 0;
        info.flags = 0;

        if (wasp_device_io(port, 0, &info, sizeof(info)) != 0)
            continue;

        if (info.vendor_id == 0x77617370u && info.device_id == 0x74696d65u)
            return port;
    }

    return -1;
}

__attribute__((noinline)) static void spin_once(volatile uint32_t* state) {
    *state = *state * 1664525u + 1013904223u;
}

static void run_interrupt_test(void) {
    int port;
    int32_t start_result = -1;
    int32_t stop_result = -1;
    volatile uint32_t marker = 0xDEADBEEFu;
    volatile uint32_t state = 0x13579BDFu;
    const uint32_t spin_limit = 1000000u;

    test_result = 0;
    irq_count = 0;
    interrupt_failed = 0;
    handler_pid = 0;
    handler_vec = -1;
    timer_running = 0;

    port = find_timer();
    if (port < 0) {
        test_result = 1;
        return;
    }
    timer_port = port;

    struct timer_set_cmd set_cmd;
    set_cmd.result = -1;
    set_cmd.timeout_ns = TIMER_INTERVAL_NS;
    set_cmd.repeat_count = 0xFFFFFFFFu;

    if (wasp_device_io(port, TIMER_CMD_SET, &set_cmd, sizeof(set_cmd)) != 0 ||
        set_cmd.result != 0) {
        test_result = 2;
        return;
    }

    if (wasp_device_io(port, TIMER_CMD_START, &start_result,
                       sizeof(start_result)) != 0 ||
        start_result != 0) {
        test_result = 3;
        return;
    }
    timer_running = 1;
    wasp_irq_enable();

    for (uint32_t i = 0; i < spin_limit && irq_count == 0; i++)
        spin_once(&state);

    if (irq_count == 0)
        test_result = 4;

    if (test_result == 0 &&
        (interrupt_failed || handler_pid != -1 || handler_vec != timer_port))
        test_result = 5;

    if (test_result == 0 && marker != 0xDEADBEEFu)
        test_result = 6;

    if (timer_running) {
        wasp_device_io(port, TIMER_CMD_STOP, &stop_result, sizeof(stop_result));
        timer_running = 0;
    }
}

int abi_interrupt(int a, int b) __attribute__((export_name("abi_interrupt")));
int abi_interrupt(int a, int b) {
    (void)a;
    (void)b;
    run_interrupt_test();
    return test_result;
}
