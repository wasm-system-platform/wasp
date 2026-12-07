#include <gtest/gtest.h>

#include <cstdlib>
#include <iostream>
#include <iterator>
#include <memory>
#include <string>

#include "framework/program.hpp"
#include "framework/program_registry.hpp"

namespace wasptest {
namespace {

class ProgramRegressionTest : public ::testing::TestWithParam<ProgramSpec> {
protected:
    void SetUp() override {
        std::string error;
        program_ = Program::load(GetParam(), error);
        ASSERT_NE(program_, nullptr)
            << "failed to load '" << GetParam().name << "': " << error;
    }

    std::unique_ptr<Program> program_;
};

TEST_P(ProgramRegressionTest, WasmMatchesNativeC) {
    const std::int32_t wasm_result = program_->runWasm();
    const int native_result = program_->runNative();

    EXPECT_EQ(native_result, wasm_result)
        << "native C and WebAssembly disagree for '" << GetParam().name << "'";
}

INSTANTIATE_TEST_SUITE_P(CPrograms, ProgramRegressionTest,
                         ::testing::ValuesIn(std::begin(kPrograms),
                                             std::end(kPrograms)),
                         [](const ::testing::TestParamInfo<ProgramSpec>& info) {
                             return std::string(info.param.name);
                         });

TEST(ProgramTraps, UnreachableTerminatesExecution) {
    const ProgramSpec spec{"unreachable", "unreachable.wasm", nullptr};

    EXPECT_EXIT(
        {
            std::string error;
            std::unique_ptr<Program> program = Program::load(spec, error);
            if (!program) {
                std::cerr << error << std::endl;
                std::exit(2);
            }
            program->runWasm();
        },
        ::testing::ExitedWithCode(1), "");
}

} // namespace
} // namespace wasptest
