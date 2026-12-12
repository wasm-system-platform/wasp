#include <gtest/gtest.h>

#include <cstdint>
#include <memory>
#include <string>

#include "devices/timer.hpp"
#include "runtime/device_manager.hpp"
#include "runtime/kernel.hpp"
#include "test_config.hpp"

namespace wasptest {
namespace {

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
