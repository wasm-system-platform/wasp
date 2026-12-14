#include <gtest/gtest.h>

#include <cstdint>
#include <fstream>
#include <iterator>
#include <memory>
#include <span>
#include <string>
#include <vector>

#include "devices/timer.hpp"
#include "runtime/device_manager.hpp"
#include "runtime/kernel.hpp"
#include "runtime/process_manager.hpp"
#include "test_config.hpp"

namespace wasptest {
namespace {

std::vector<std::uint8_t> readProgram(const std::string& name) {
    const std::string path = std::string(WASP_TEST_PROGRAM_DIR) + "/" + name;
    std::ifstream file(path, std::ios::binary);
    return std::vector<std::uint8_t>(std::istreambuf_iterator<char>(file),
                                     std::istreambuf_iterator<char>());
}

TEST(AbiMmu, HandlesPageFaultsAndBulkMemory) {
    const std::string path =
        std::string(WASP_TEST_PROGRAM_DIR) + "/abi_mmu.wasm";

    Expected<std::shared_ptr<runtime::Kernel>> kernel =
        runtime::Kernel::create(path);
    ASSERT_TRUE(kernel) << kernel.error().toString();

    Expected<std::int32_t> result = (*kernel)->callRet("abi_test", 0, 0);
    ASSERT_TRUE(result) << result.error().toString();
    EXPECT_EQ(0, *result);
}

TEST(AbiMmu, HandlesUserspacePageFault) {
    const std::string path =
        std::string(WASP_TEST_PROGRAM_DIR) + "/abi_page_fault.wasm";

    Expected<std::shared_ptr<runtime::Kernel>> kernel =
        runtime::Kernel::create(path);
    ASSERT_TRUE(kernel) << kernel.error().toString();

    std::vector<std::uint8_t> child_bytes =
        readProgram("abi_page_fault_child.wasm");
    ASSERT_FALSE(child_bytes.empty());

    runtime::ProcessManager& manager = (*kernel)->getProcessManager();
    std::uint32_t pid = 0;
    std::span<const std::uint8_t> child_span(child_bytes);

    EXPECT_EQ(Errno::success, manager.createProcess(**kernel, child_span, pid));

    Expected<void> ran =
        (*kernel)->call("abi_userspace_fault", static_cast<std::int32_t>(pid));
    ASSERT_TRUE(ran) << ran.error().toString();

    std::shared_ptr<runtime::Process> process;
    ASSERT_EQ(Errno::success, manager.getProcess(pid, process));
    ASSERT_NE(nullptr, process);

    std::uint32_t marker = 0;
    ASSERT_TRUE(process->getGlobalState().getMemory().load(0x2000, marker));
    EXPECT_EQ(0xC0DEF00Du, marker);

    std::uint32_t result = 0;
    ASSERT_TRUE(process->getGlobalState().getMemory().load(0x2004, result));
    EXPECT_EQ(0xA5A5F00Du, result);

    std::uint32_t guard_check = 0;
    ASSERT_TRUE(
        process->getGlobalState().getMemory().load(0x2008, guard_check));
    EXPECT_EQ(0u, guard_check);

    Expected<std::int32_t> handler_check = (*kernel)->callRet(
        "abi_page_fault_check", static_cast<std::int32_t>(0x80000000u), 1);
    ASSERT_TRUE(handler_check) << handler_check.error().toString();
    EXPECT_EQ(1, *handler_check);
}

TEST(AbiMmu, HandlesI32Store16VirtualMemory) {
    const std::string path =
        std::string(WASP_TEST_PROGRAM_DIR) + "/abi_store16.wasm";

    Expected<std::shared_ptr<runtime::Kernel>> kernel =
        runtime::Kernel::create(path);
    ASSERT_TRUE(kernel) << kernel.error().toString();

    Expected<std::int32_t> result = (*kernel)->callRet("abi_test", 0, 0);
    ASSERT_TRUE(result) << result.error().toString();
    EXPECT_EQ(0, *result);
}

TEST(AbiMmu, HandlesI64LoadVirtualMemory) {
    const std::string path =
        std::string(WASP_TEST_PROGRAM_DIR) + "/abi_load64.wasm";

    Expected<std::shared_ptr<runtime::Kernel>> kernel =
        runtime::Kernel::create(path);
    ASSERT_TRUE(kernel) << kernel.error().toString();

    Expected<std::int32_t> result = (*kernel)->callRet("abi_test", 0, 0);
    ASSERT_TRUE(result) << result.error().toString();
    EXPECT_EQ(0, *result);
}

TEST(AbiMmu, HandlesI32Load16UVirtualMemory) {
    const std::string path =
        std::string(WASP_TEST_PROGRAM_DIR) + "/abi_load16_u.wasm";

    Expected<std::shared_ptr<runtime::Kernel>> kernel =
        runtime::Kernel::create(path);
    ASSERT_TRUE(kernel) << kernel.error().toString();

    Expected<std::int32_t> result = (*kernel)->callRet("abi_test", 0, 0);
    ASSERT_TRUE(result) << result.error().toString();
    EXPECT_EQ(0, *result);
}

TEST(AbiMmu, HandlesI32Load8SVirtualMemory) {
    const std::string path =
        std::string(WASP_TEST_PROGRAM_DIR) + "/abi_load8_s.wasm";

    Expected<std::shared_ptr<runtime::Kernel>> kernel =
        runtime::Kernel::create(path);
    ASSERT_TRUE(kernel) << kernel.error().toString();

    Expected<std::int32_t> result = (*kernel)->callRet("abi_test", 0, 0);
    ASSERT_TRUE(result) << result.error().toString();
    EXPECT_EQ(0, *result);
}

TEST(AbiMmu, HandlesI64Store32VirtualMemory) {
    const std::string path =
        std::string(WASP_TEST_PROGRAM_DIR) + "/abi_store32.wasm";

    Expected<std::shared_ptr<runtime::Kernel>> kernel =
        runtime::Kernel::create(path);
    ASSERT_TRUE(kernel) << kernel.error().toString();

    Expected<std::int32_t> result = (*kernel)->callRet("abi_test", 0, 0);
    ASSERT_TRUE(result) << result.error().toString();
    EXPECT_EQ(0, *result);
}

TEST(AbiI64Store, VirtualMemoryStore) {
    const std::string path =
        std::string(WASP_TEST_PROGRAM_DIR) + "/abi_i64_store.wasm";

    Expected<std::shared_ptr<runtime::Kernel>> kernel =
        runtime::Kernel::create(path);
    ASSERT_TRUE(kernel) << kernel.error().toString();

    Expected<std::int32_t> result = (*kernel)->callRet("abi_i64_store", 0, 0);
    ASSERT_TRUE(result) << result.error().toString();
    EXPECT_EQ(0, *result);
}

TEST(AbiProcessSwitch, RunsChildInItsOwnContext) {
    const std::string path =
        std::string(WASP_TEST_PROGRAM_DIR) + "/abi_process_switch.wasm";

    Expected<std::shared_ptr<runtime::Kernel>> kernel =
        runtime::Kernel::create(path);
    ASSERT_TRUE(kernel) << kernel.error().toString();

    std::vector<std::uint8_t> child_bytes =
        readProgram("abi_process_child.wasm");
    ASSERT_FALSE(child_bytes.empty());

    runtime::ProcessManager& manager = (*kernel)->getProcessManager();
    std::uint32_t pid = 0;
    std::span<const std::uint8_t> child_span(child_bytes);

    EXPECT_EQ(Errno::success, manager.createProcess(**kernel, child_span, pid));

    Expected<void> started =
        (*kernel)->call("abi_process_switch", static_cast<std::int32_t>(pid));
    ASSERT_TRUE(started) << started.error().toString();

    std::shared_ptr<runtime::Process> process;
    ASSERT_EQ(Errno::success, manager.getProcess(pid, process));
    ASSERT_NE(nullptr, process);

    std::uint32_t marker = 0;
    ASSERT_TRUE(process->getGlobalState().getMemory().load(0x2000, marker));
    EXPECT_EQ(0xC0DEF00Du, marker);

    std::uint32_t syscall_result = 0;
    ASSERT_TRUE(
        process->getGlobalState().getMemory().load(0x2004, syscall_result));
    EXPECT_EQ(0x12345678u, syscall_result);

    std::uint32_t guard_check = 0;
    ASSERT_TRUE(
        process->getGlobalState().getMemory().load(0x2008, guard_check));
    EXPECT_EQ(0u, guard_check);

    Expected<std::int32_t> syscall_ok = (*kernel)->callRet(
        "abi_syscall_check", static_cast<std::int32_t>(pid), 0);
    ASSERT_TRUE(syscall_ok) << syscall_ok.error().toString();
    EXPECT_EQ(1, *syscall_ok);

    Expected<std::int32_t> alive =
        (*kernel)->callRet("abi_process_alive", 0, 0);
    ASSERT_TRUE(alive) << alive.error().toString();
    EXPECT_EQ(42, *alive);
}

TEST(AbiProcessSwitch, ResumesClonedProcesses) {
    const std::string path =
        std::string(WASP_TEST_PROGRAM_DIR) + "/abi_process_resume.wasm";

    Expected<std::shared_ptr<runtime::Kernel>> kernel =
        runtime::Kernel::create(path);
    ASSERT_TRUE(kernel) << kernel.error().toString();

    std::vector<std::uint8_t> child_bytes =
        readProgram("abi_process_resume_child.wasm");
    ASSERT_FALSE(child_bytes.empty());

    runtime::ProcessManager& manager = (*kernel)->getProcessManager();
    std::uint32_t parent_pid = 0;
    std::span<const std::uint8_t> child_span(child_bytes);

    EXPECT_EQ(Errno::success,
              manager.createProcess(**kernel, child_span, parent_pid));

    Expected<void> started = (*kernel)->call(
        "abi_start_parent", static_cast<std::int32_t>(parent_pid));
    ASSERT_TRUE(started) << started.error().toString();

    std::shared_ptr<runtime::Process> parent;
    ASSERT_EQ(Errno::success, manager.getProcess(parent_pid, parent));
    ASSERT_NE(nullptr, parent);

    auto load = [](runtime::Process& process, std::uint32_t addr) {
        std::uint32_t value = 0;
        EXPECT_TRUE(process.getGlobalState().getMemory().load(addr, value));
        return value;
    };

    EXPECT_EQ(0x50415245u, load(*parent, 0x2000));
    const std::uint32_t child1_pid = load(*parent, 0x2004);
    const std::uint32_t child2_pid = load(*parent, 0x2008);
    EXPECT_EQ(0u, load(*parent, 0x200C));
    EXPECT_EQ(0u, load(*parent, 0x2010));

    EXPECT_NE(0u, child1_pid);
    EXPECT_NE(0u, child2_pid);
    EXPECT_NE(parent_pid, child1_pid);
    EXPECT_NE(parent_pid, child2_pid);
    EXPECT_NE(child1_pid, child2_pid);

    std::shared_ptr<runtime::Process> child1;
    std::shared_ptr<runtime::Process> child2;
    ASSERT_EQ(Errno::success, manager.getProcess(child1_pid, child1));
    ASSERT_EQ(Errno::success, manager.getProcess(child2_pid, child2));
    ASSERT_NE(nullptr, child1);
    ASSERT_NE(nullptr, child2);

    /* Neither cloned process has run yet. */
    EXPECT_EQ(0u, load(*child1, 0x2020));
    EXPECT_EQ(0u, load(*child2, 0x2030));

    Expected<void> resumed1 = (*kernel)->call(
        "abi_resume_child", static_cast<std::int32_t>(child1_pid));
    ASSERT_TRUE(resumed1) << resumed1.error().toString();

    EXPECT_EQ(0x4348494Cu, load(*child1, 0x2020));
    EXPECT_EQ(0u, load(*child1, 0x2024));
    EXPECT_EQ(0u, load(*child1, 0x2028));

    EXPECT_EQ(0u, load(*child2, 0x2030));

    Expected<void> resumed2 = (*kernel)->call(
        "abi_resume_child", static_cast<std::int32_t>(child2_pid));
    ASSERT_TRUE(resumed2) << resumed2.error().toString();

    EXPECT_EQ(0x4348494Cu, load(*child2, 0x2030));
    EXPECT_EQ(0u, load(*child2, 0x2034));
    EXPECT_EQ(0u, load(*child2, 0x2038));

    /* Child activity must not disturb the parent or the other child. */
    EXPECT_EQ(0x50415245u, load(*parent, 0x2000));
    EXPECT_EQ(child1_pid, load(*parent, 0x2004));
    EXPECT_EQ(child2_pid, load(*parent, 0x2008));
    EXPECT_EQ(0u, load(*parent, 0x200C));
    EXPECT_EQ(0u, load(*parent, 0x2010));
    EXPECT_EQ(0x4348494Cu, load(*child1, 0x2020));
    EXPECT_EQ(0u, load(*child1, 0x2024));
}

TEST(AbiCheckpoint, RestoresSetjmpLongjmpAndSignalState) {
    const std::string path =
        std::string(WASP_TEST_PROGRAM_DIR) + "/abi_checkpoint.wasm";

    Expected<std::shared_ptr<runtime::Kernel>> kernel =
        runtime::Kernel::create(path);
    ASSERT_TRUE(kernel) << kernel.error().toString();

    std::vector<std::uint8_t> child_bytes =
        readProgram("abi_checkpoint_child.wasm");
    ASSERT_FALSE(child_bytes.empty());

    runtime::ProcessManager& manager = (*kernel)->getProcessManager();
    std::uint32_t pid = 0;
    std::span<const std::uint8_t> child_span(child_bytes);

    EXPECT_EQ(Errno::success, manager.createProcess(**kernel, child_span, pid));

    Expected<void> started =
        (*kernel)->call("abi_start_process", static_cast<std::int32_t>(pid));
    ASSERT_TRUE(started) << started.error().toString();

    std::shared_ptr<runtime::Process> process;
    ASSERT_EQ(Errno::success, manager.getProcess(pid, process));
    ASSERT_NE(nullptr, process);

    auto load = [&](std::uint32_t addr) {
        std::uint32_t value = 0;
        EXPECT_TRUE(process->getGlobalState().getMemory().load(addr, value));
        return value;
    };

    EXPECT_EQ(0u, load(0x100000));
    EXPECT_EQ(17u, load(0x100004));
    EXPECT_EQ(46u, load(0x100008));
    EXPECT_EQ(29u, load(0x10000C));
    EXPECT_EQ(31u, load(0x100010));
    EXPECT_EQ(0x1111u, load(0x100014));
    EXPECT_EQ(32u, load(0x100018));
    EXPECT_EQ(0x5555u, load(0x10001C));
    EXPECT_EQ(1u, load(0x100020));
    EXPECT_EQ(33u, load(0x100024));
    EXPECT_EQ(0x1111u, load(0x100028));
    EXPECT_EQ(0xC0DEF00Du, load(0x10002C));

    Expected<std::int32_t> checked = (*kernel)->callRet(
        "abi_checkpoint_check", static_cast<std::int32_t>(pid), 0);
    ASSERT_TRUE(checked) << checked.error().toString();
    EXPECT_EQ(1, *checked);
}

TEST(AbiContext, SwitchesNestedContexts) {
    const std::string path =
        std::string(WASP_TEST_PROGRAM_DIR) + "/abi_context_switch.wasm";

    Expected<std::shared_ptr<runtime::Kernel>> kernel =
        runtime::Kernel::create(path);
    ASSERT_TRUE(kernel) << kernel.error().toString();

    Expected<std::int32_t> result =
        (*kernel)->callRet("abi_context_switch_test", 0, 0);
    ASSERT_TRUE(result) << result.error().toString();
    EXPECT_EQ(0, *result);
}

TEST(AbiSignal, DeliversHandlerAndResumesProcess) {
    const std::string path =
        std::string(WASP_TEST_PROGRAM_DIR) + "/abi_signal.wasm";

    Expected<std::shared_ptr<runtime::Kernel>> kernel =
        runtime::Kernel::create(path);
    ASSERT_TRUE(kernel) << kernel.error().toString();

    std::vector<std::uint8_t> child_bytes =
        readProgram("abi_signal_child.wasm");
    ASSERT_FALSE(child_bytes.empty());

    runtime::ProcessManager& manager = (*kernel)->getProcessManager();
    std::uint32_t pid = 0;
    std::span<const std::uint8_t> child_span(child_bytes);

    EXPECT_EQ(Errno::success, manager.createProcess(**kernel, child_span, pid));

    Expected<void> started =
        (*kernel)->call("abi_start_process", static_cast<std::int32_t>(pid));
    ASSERT_TRUE(started) << started.error().toString();

    std::shared_ptr<runtime::Process> process;
    ASSERT_EQ(Errno::success, manager.getProcess(pid, process));
    ASSERT_NE(nullptr, process);

    auto load = [&](std::uint32_t addr) {
        std::uint32_t value = 0;
        EXPECT_TRUE(process->getGlobalState().getMemory().load(addr, value));
        return value;
    };

    EXPECT_EQ(0x5349474Eu, load(0x2008));
    EXPECT_EQ(2u, load(0x2000));
    EXPECT_EQ(7u, load(0x2004));
    EXPECT_EQ(0u, load(0x200C));
    EXPECT_EQ(1u, load(0x2010));

    Expected<std::int32_t> checked = (*kernel)->callRet(
        "abi_signal_check", static_cast<std::int32_t>(pid), 0);
    ASSERT_TRUE(checked) << checked.error().toString();
    EXPECT_EQ(1, *checked);
}

TEST(AbiInterrupt, TimerInterruptHandler) {
    runtime::DeviceManager::instance().plugIn(std::make_shared<Timer>());

    const std::string path =
        std::string(WASP_TEST_PROGRAM_DIR) + "/abi_interrupt.wasm";

    Expected<std::shared_ptr<runtime::Kernel>> kernel =
        runtime::Kernel::create(path);
    ASSERT_TRUE(kernel) << kernel.error().toString();

    Expected<std::int32_t> result = (*kernel)->callRet("abi_interrupt", 0, 0);
    ASSERT_TRUE(result) << result.error().toString();
    EXPECT_EQ(0, *result);
}

TEST(AbiInterrupt, UserspaceInterruptAfterProcessResume) {
    runtime::DeviceManager::instance().plugIn(std::make_shared<Timer>());

    const std::string path =
        std::string(WASP_TEST_PROGRAM_DIR) + "/abi_userspace_interrupt.wasm";

    Expected<std::shared_ptr<runtime::Kernel>> kernel =
        runtime::Kernel::create(path);
    ASSERT_TRUE(kernel) << kernel.error().toString();

    std::vector<std::uint8_t> child_bytes =
        readProgram("abi_userspace_interrupt_child.wasm");
    ASSERT_FALSE(child_bytes.empty());

    runtime::ProcessManager& manager = (*kernel)->getProcessManager();
    std::uint32_t parent_pid = 0;
    std::span<const std::uint8_t> child_span(child_bytes);

    EXPECT_EQ(Errno::success,
              manager.createProcess(**kernel, child_span, parent_pid));

    Expected<void> started = (*kernel)->call(
        "abi_start_parent", static_cast<std::int32_t>(parent_pid));
    ASSERT_TRUE(started) << started.error().toString();

    std::shared_ptr<runtime::Process> parent;
    ASSERT_EQ(Errno::success, manager.getProcess(parent_pid, parent));
    ASSERT_NE(nullptr, parent);

    auto load = [](runtime::Process& process, std::uint32_t addr) {
        std::uint32_t value = 0;
        EXPECT_TRUE(process.getGlobalState().getMemory().load(addr, value));
        return value;
    };

    EXPECT_EQ(0x50415245u, load(*parent, 0x2000));
    const std::uint32_t child_pid = load(*parent, 0x2004);
    EXPECT_EQ(0u, load(*parent, 0x2008));
    EXPECT_NE(0u, child_pid);
    EXPECT_NE(parent_pid, child_pid);

    std::shared_ptr<runtime::Process> child;
    ASSERT_EQ(Errno::success, manager.getProcess(child_pid, child));
    ASSERT_NE(nullptr, child);

    EXPECT_EQ(0u, load(*child, 0x2020));

    Expected<void> resumed = (*kernel)->call(
        "abi_resume_child", static_cast<std::int32_t>(child_pid));
    ASSERT_TRUE(resumed) << resumed.error().toString();

    EXPECT_EQ(0x4348494Cu, load(*child, 0x2020));
    EXPECT_GE(load(*child, 0x2024), 3u);
    EXPECT_EQ(0u, load(*child, 0x2028));

    Expected<std::int32_t> checked = (*kernel)->callRet(
        "abi_interrupt_check", static_cast<std::int32_t>(child_pid), 0);
    ASSERT_TRUE(checked) << checked.error().toString();
    EXPECT_EQ(1, *checked);

    /* The parent's state must remain isolated from the child's execution. */
    EXPECT_EQ(0x50415245u, load(*parent, 0x2000));
    EXPECT_EQ(child_pid, load(*parent, 0x2004));
    EXPECT_EQ(0u, load(*parent, 0x2008));
}

} // namespace
} // namespace wasptest
