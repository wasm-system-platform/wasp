/* ABI regression support for timer interrupts during userspace execution.
 *
 * The kernel module clones a process, resumes the cloned context, and lets it
 * start the real WASP timer device.  The child process then runs and completes
 * syscalls while the timer delivers repeated interrupts from process context.
 * The interrupt handler records the pid and vector and stops the timer after
 * enough userspace interrupts.
 */
#include <stdbool.h>
#include <stdint.h>

#define TEST_CLONE_SYSCALL 80
#define TEST_START_TIMER_SYSCALL 81
#define TEST_TIMER_COUNT_SYSCALL 82
#define TEST_FINISH_SYSCALL 83

#define TIMER_CMD_START 256
#define TIMER_CMD_STOP 257
#define TIMER_CMD_SET 258
#define TIMER_CMD_GET_TIME 259

#define TIMER_INTERVAL_NS 1000000u
#define TIMER_PORT_LIMIT 8
#define TARGET_IRQS 3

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

struct timer_time_get_cmd {
    int32_t result;
    uint64_t timestamp_ns;
} __attribute__((packed));

int wasp_process_run(int pid, int execve_stack)
    __attribute__((import_module("process"), import_name("run")));
int wasp_process_clone(int pid, int* child_pid_out)
    __attribute__((import_module("process"), import_name("clone")));
int wasp_process_resume(int pid, int retval)
    __attribute__((import_module("process"), import_name("resume")));
int wasp_device_io(int port, int cmd, void* buffer, unsigned int size)
    __attribute__((import_module("device"), import_name("io")));
int wasp_irq_enable(void)
    __attribute__((import_module("interrupt"), import_name("enable")));

static volatile int target_pid = -1;
static volatile int timer_port = -1;
static volatile int timer_running;
static volatile int process_irq_count;
static volatile int kernel_irq_count;
static volatile int handler_failed;
static volatile int last_syscall_pid = -1;
static volatile int syscall_count;
static volatile int epilogue_stall_done;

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

static int start_timer(void) {
    if (timer_port < 0) {
        timer_port = find_timer();
        if (timer_port < 0)
            return -1;
    }

    struct timer_set_cmd set_cmd;
    set_cmd.result = -1;
    set_cmd.timeout_ns = TIMER_INTERVAL_NS;
    set_cmd.repeat_count = 0xFFFFFFFFu;

    if (wasp_device_io(timer_port, TIMER_CMD_SET, &set_cmd, sizeof(set_cmd)) !=
            0 ||
        set_cmd.result != 0)
        return -2;

    int32_t start_result = -1;
    if (wasp_device_io(timer_port, TIMER_CMD_START, &start_result,
                       sizeof(start_result)) != 0 ||
        start_result != 0)
        return -3;

    timer_running = 1;
    return 0;
}

static void stop_timer(void) {
    if (!timer_running)
        return;

    int32_t stop_result = -1;
    (void)wasp_device_io(timer_port, TIMER_CMD_STOP, &stop_result,
                         sizeof(stop_result));
    timer_running = 0;
}

void interrupt_handler(int pid, int vec)
    __attribute__((export_name("interrupt_handler")));
void interrupt_handler(int pid, int vec) {
    volatile int handler_guard = 0x5A5A;

    if (vec != timer_port)
        handler_failed = 1;

    if (pid == -1) {
        kernel_irq_count++;
    } else if (pid == target_pid) {
        process_irq_count++;
    } else {
        handler_failed = 1;
    }

    if (handler_guard != 0x5A5A)
        handler_failed = 1;

    /* Keep the first process interrupt in the kernel long enough for another
     * timer tick to be queued, exercising pending IRQ delivery right after
     * the interrupt epilogue switches back to the process. */
    if (process_irq_count == 1 && !epilogue_stall_done) {
        epilogue_stall_done = 1;

        struct timer_time_get_cmd start_cmd;
        start_cmd.result = -1;
        start_cmd.timestamp_ns = 0;
        if (wasp_device_io(timer_port, TIMER_CMD_GET_TIME, &start_cmd,
                           sizeof(start_cmd)) != 0 ||
            start_cmd.result != 0) {
            handler_failed = 1;
        } else {
            const uint64_t deadline =
                start_cmd.timestamp_ns + 3ULL * TIMER_INTERVAL_NS;
            for (;;) {
                struct timer_time_get_cmd now_cmd;
                now_cmd.result = -1;
                now_cmd.timestamp_ns = 0;
                if (wasp_device_io(timer_port, TIMER_CMD_GET_TIME, &now_cmd,
                                   sizeof(now_cmd)) != 0 ||
                    now_cmd.result != 0) {
                    handler_failed = 1;
                    break;
                }
                if (now_cmd.timestamp_ns >= deadline)
                    break;
            }
        }
    }

    if (process_irq_count >= TARGET_IRQS && timer_running)
        stop_timer();
}

int sys_call_handler(int pid, int nr, int a0, int a1, int a2, int a3, int a4,
                     int a5) __attribute__((export_name("sys_call_handler")));
int sys_call_handler(int pid, int nr, int a0, int a1, int a2, int a3, int a4,
                     int a5) {
    (void)a0;
    (void)a1;
    (void)a2;
    (void)a3;
    (void)a4;
    (void)a5;

    last_syscall_pid = pid;
    syscall_count++;

    if (pid != target_pid) {
        handler_failed = 1;
        return -1;
    }

    if (nr == TEST_CLONE_SYSCALL) {
        int child_pid = -1;
        int result = wasp_process_clone(pid, &child_pid);
        if (result != 0)
            return result;
        return child_pid;
    }

    if (nr == TEST_START_TIMER_SYSCALL)
        return start_timer();

    if (nr == TEST_TIMER_COUNT_SYSCALL)
        return process_irq_count;

    if (nr == TEST_FINISH_SYSCALL) {
        stop_timer();
        return process_irq_count;
    }

    return -1;
}

void page_fault_handler(int pid, unsigned long fault_addr, bool is_write)
    __attribute__((export_name("page_fault_handler")));
void page_fault_handler(int pid, unsigned long fault_addr, bool is_write) {
    (void)pid;
    (void)fault_addr;
    (void)is_write;
}

void abi_start_parent(int pid) __attribute__((export_name("abi_start_parent")));
void abi_start_parent(int pid) {
    target_pid = pid;
    timer_port = -1;
    timer_running = 0;
    process_irq_count = 0;
    kernel_irq_count = 0;
    handler_failed = 0;
    last_syscall_pid = -1;
    syscall_count = 0;
    epilogue_stall_done = 0;

    wasp_irq_enable();
    (void)wasp_process_run(pid, 0);
}

void abi_resume_child(int pid) __attribute__((export_name("abi_resume_child")));
void abi_resume_child(int pid) {
    target_pid = pid;
    (void)wasp_process_resume(pid, 0);
}

int abi_interrupt_check(int expected_pid, int unused)
    __attribute__((export_name("abi_interrupt_check")));
int abi_interrupt_check(int expected_pid, int unused) {
    (void)unused;

    if (handler_failed)
        return 0;
    if (timer_port < 0)
        return 0;
    if (target_pid != expected_pid)
        return 0;
    if (last_syscall_pid != expected_pid)
        return 0;
    if (process_irq_count < TARGET_IRQS)
        return 0;

    return 1;
}
