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

} // namespace
} // namespace wasptest
