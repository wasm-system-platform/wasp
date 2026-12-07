#include <gtest/gtest.h>

#include <iomanip>
#include <iostream>
#include <iterator>
#include <memory>
#include <string>

#include "framework/program.hpp"
#include "framework/program_registry.hpp"

namespace wasptest {
namespace {

class ProgramPerformanceTest : public ::testing::TestWithParam<ProgramSpec> {
protected:
    void SetUp() override {
        std::string error;
        program_ = Program::load(GetParam(), error);
        ASSERT_NE(program_, nullptr)
            << "failed to load '" << GetParam().name << "': " << error;
    }

    std::unique_ptr<Program> program_;
};

TEST_P(ProgramPerformanceTest, ReportsAgainstNativeC) {
    const Program::Measurement native = program_->measureNative();
    const Program::Measurement wasm = program_->measureWasm();

    /* Correctness is a hard requirement. Timing is informational only. */
    EXPECT_EQ(native.value, wasm.value)
        << "native C and WebAssembly disagree for '" << GetParam().name << "'";

    const double native_ms =
        static_cast<double>(native.elapsed.count()) / 1'000'000.0;
    const double wasm_ms =
        static_cast<double>(wasm.elapsed.count()) / 1'000'000.0;

    double overhead_pct = 0.0;
    if (native.elapsed.count() > 0)
        overhead_pct = (wasm_ms / native_ms - 1.0) * 100.0;

    RecordProperty("native_ns", std::to_string(native.elapsed.count()));
    RecordProperty("wasm_ns", std::to_string(wasm.elapsed.count()));

    std::cout << "[perf] " << GetParam().name << ": native " << std::fixed
              << std::setprecision(3) << native_ms << " ms, interpreter "
              << wasm_ms << " ms (+" << std::setprecision(1) << overhead_pct
              << "%)" << std::endl;
}

INSTANTIATE_TEST_SUITE_P(CPrograms, ProgramPerformanceTest,
                         ::testing::ValuesIn(std::begin(kPrograms),
                                             std::end(kPrograms)),
                         [](const ::testing::TestParamInfo<ProgramSpec>& info) {
                             return std::string(info.param.name);
                         });

} // namespace
} // namespace wasptest
