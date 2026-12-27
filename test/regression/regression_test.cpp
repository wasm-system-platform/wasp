#include <gtest/gtest.h>

#include <cstdint>
#include <cstdlib>
#include <fstream>
#include <iostream>
#include <iterator>
#include <memory>
#include <string>
#include <vector>

#include "framework/program.hpp"
#include "framework/program_registry.hpp"
#include "grammar/module.hpp"
#include "test_config.hpp"
#include "util/byte_cursor.hpp"

namespace wasptest {
namespace {

std::vector<std::uint8_t> readWasmFile(const std::string& file_name) {
    const std::string path =
        std::string(WASP_TEST_PROGRAM_DIR) + "/" + file_name;

    std::ifstream file(path, std::ios::binary | std::ios::ate);
    if (!file)
        return {};

    const std::streampos size = file.tellg();
    if (size < 0)
        return {};

    file.seekg(0, std::ios::beg);
    std::vector<std::uint8_t> bytes(static_cast<std::size_t>(size));
    file.read(reinterpret_cast<char*>(bytes.data()),
              static_cast<std::streamsize>(bytes.size()));
    if (!file)
        return {};

    return bytes;
}

template <typename T>
bool containsInstruction(const grammar::Expression& expression);

template <typename T>
bool containsInstruction(
    const std::vector<grammar::Instruction>& instructions) {
    for (const grammar::Instruction& instruction : instructions) {
        if (instruction->is<T>())
            return true;

        if (instruction->is<grammar::Block>()) {
            if (containsInstruction<T>(
                    instruction->as<grammar::Block>().getInstruction()))
                return true;
        } else if (instruction->is<grammar::Loop>()) {
            if (containsInstruction<T>(
                    instruction->as<grammar::Loop>().getInstruction()))
                return true;
        } else if (instruction->is<grammar::IfElse>()) {
            const grammar::IfElse& if_else = instruction->as<grammar::IfElse>();
            if (containsInstruction<T>(if_else.getThenExpr()))
                return true;
            if (if_else.hasElseExpression() &&
                containsInstruction<T>(if_else.getElseExpr()))
                return true;
        }
    }

    return false;
}

template <typename T>
bool containsInstruction(const grammar::Expression& expression) {
    return containsInstruction<T>(expression.getInstructions());
}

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

TEST(ProgramInstructions, VoidCallUsesCallIndirect) {
    const std::vector<std::uint8_t> bytes = readWasmFile("void_call.wasm");
    ASSERT_FALSE(bytes.empty()) << "failed to read void_call.wasm";

    ByteCursor cursor(bytes);
    Expected<grammar::Module> module = grammar::Module::parse(cursor);
    ASSERT_TRUE(module) << module.error().toString();

    bool found = false;
    for (const grammar::Function& function :
         module->getCodeSection().getFunctions()) {
        if (containsInstruction<grammar::CallIndirect>(function.getBody())) {
            found = true;
            break;
        }
    }

    EXPECT_TRUE(found) << "void_call.wasm does not contain call_indirect";
}

TEST(ProgramInstructions, BulkMemoryUsesFillAndCopy) {
    const std::vector<std::uint8_t> bytes = readWasmFile("bulk_memory.wasm");
    ASSERT_FALSE(bytes.empty()) << "failed to read bulk_memory.wasm";

    ByteCursor cursor(bytes);
    Expected<grammar::Module> module = grammar::Module::parse(cursor);
    ASSERT_TRUE(module) << module.error().toString();

    bool found_fill = false;
    bool found_copy = false;
    for (const grammar::Function& function :
         module->getCodeSection().getFunctions()) {
        found_fill = found_fill || containsInstruction<grammar::MemoryFill>(
                                       function.getBody());
        found_copy = found_copy || containsInstruction<grammar::MemoryCopy>(
                                       function.getBody());
    }

    EXPECT_TRUE(found_fill) << "bulk_memory.wasm does not contain memory.fill";
    EXPECT_TRUE(found_copy) << "bulk_memory.wasm does not contain memory.copy";
}

TEST(ProgramInstructions, AbiI64StoreUsesI64Store) {
    const std::vector<std::uint8_t> bytes = readWasmFile("abi_i64_store.wasm");
    ASSERT_FALSE(bytes.empty()) << "failed to read abi_i64_store.wasm";

    ByteCursor cursor(bytes);
    Expected<grammar::Module> module = grammar::Module::parse(cursor);
    ASSERT_TRUE(module) << module.error().toString();

    bool found = false;
    for (const grammar::Function& function :
         module->getCodeSection().getFunctions()) {
        if (containsInstruction<grammar::I64Store>(function.getBody())) {
            found = true;
            break;
        }
    }

    EXPECT_TRUE(found) << "abi_i64_store.wasm does not contain i64.store";
}

TEST(ProgramInstructions, BranchControlUsesRuntimeBranches) {
    const std::vector<std::uint8_t> bytes = readWasmFile("branch_control.wasm");
    ASSERT_FALSE(bytes.empty()) << "failed to read branch_control.wasm";

    ByteCursor cursor(bytes);
    Expected<grammar::Module> module = grammar::Module::parse(cursor);
    ASSERT_TRUE(module) << module.error().toString();

    bool found_branch = false;
    bool found_branch_if = false;
    for (const grammar::Function& function :
         module->getCodeSection().getFunctions()) {
        found_branch = found_branch ||
                       containsInstruction<grammar::Branch>(function.getBody());
        found_branch_if =
            found_branch_if ||
            containsInstruction<grammar::BranchIf>(function.getBody());
    }

    EXPECT_TRUE(found_branch) << "branch_control.wasm lacks br";
    EXPECT_TRUE(found_branch_if) << "branch_control.wasm lacks br_if";
}

TEST(ProgramInstructions, BranchNotTakenUsesBranchIf) {
    const std::vector<std::uint8_t> bytes =
        readWasmFile("branch_br_if_not_taken.wasm");
    ASSERT_FALSE(bytes.empty()) << "failed to read branch_br_if_not_taken.wasm";

    ByteCursor cursor(bytes);
    Expected<grammar::Module> module = grammar::Module::parse(cursor);
    ASSERT_TRUE(module) << module.error().toString();

    bool found_branch_if = false;
    for (const grammar::Function& function :
         module->getCodeSection().getFunctions()) {
        found_branch_if =
            found_branch_if ||
            containsInstruction<grammar::BranchIf>(function.getBody());
    }

    EXPECT_TRUE(found_branch_if) << "branch_br_if_not_taken.wasm lacks br_if";
}

TEST(DylinkSectionParser, ParsesLibraryFixture) {
    const std::vector<std::uint8_t> bytes = readWasmFile("libminc.so");
    ASSERT_FALSE(bytes.empty()) << "failed to read libminc.so";

    ByteCursor cursor(bytes);
    Expected<grammar::Module> module = grammar::Module::parse(cursor);
    ASSERT_TRUE(module) << module.error().toString();

    const grammar::DylinkSection& dylink = module->getDylinkSection();
    ASSERT_TRUE(dylink.hasMemoryInfo());
    EXPECT_FALSE(dylink.hasNeeded());

    const grammar::DylinkMemoryInfo& memory_info = dylink.getMemoryInfo();
    EXPECT_EQ(memory_info.getMemorySize(), 4u);
    EXPECT_EQ(memory_info.getMemoryAlignment(), 2u);
    EXPECT_EQ(memory_info.getTableSize(), 0u);
    EXPECT_EQ(memory_info.getTableAlignment(), 0u);
}

TEST(DylinkSectionParser, ParsesExecutableFixture) {
    const std::vector<std::uint8_t> bytes = readWasmFile("dynamic_exec.wasm");
    ASSERT_FALSE(bytes.empty()) << "failed to read dynamic_exec.wasm";

    ByteCursor cursor(bytes);
    Expected<grammar::Module> module = grammar::Module::parse(cursor);
    ASSERT_TRUE(module) << module.error().toString();

    const grammar::DylinkSection& dylink = module->getDylinkSection();
    ASSERT_TRUE(dylink.hasMemoryInfo());
    ASSERT_TRUE(dylink.hasNeeded());

    const grammar::DylinkMemoryInfo& memory_info = dylink.getMemoryInfo();
    EXPECT_EQ(memory_info.getMemorySize(), 0u);
    EXPECT_EQ(memory_info.getMemoryAlignment(), 4u);
    EXPECT_EQ(memory_info.getTableSize(), 1u);
    EXPECT_EQ(memory_info.getTableAlignment(), 0u);

    const grammar::DylinkNeeded& needed = dylink.getNeeded();
    ASSERT_EQ(needed.getNeeded().size(), 1u);
    EXPECT_EQ(needed.getNeeded()[0].value(), "libminc.so");
}

TEST(DylinkSectionParser, RejectsInvalidSubsectionLengths) {
    const std::vector<std::vector<std::uint8_t>> malformed_sections = {
        // Memory info payload shorter than four u32 values.
        {0x01, 0x03, 0x00, 0x00, 0x00},
        // Memory info payload has trailing bytes.
        {0x01, 0x05, 0x00, 0x00, 0x00, 0x00, 0x00},
        // Subsection length exceeds the remaining section bytes.
        {0x01, 0x05, 0x00, 0x00, 0x00, 0x00},
        // Needed count is larger than the subsection payload.
        {0x02, 0x05, 0xff, 0xff, 0xff, 0xff, 0x0f},
        // Needed payload has trailing bytes after its entries.
        {0x02, 0x02, 0x00, 0x00},
        // Needed name is truncated within the subsection payload.
        {0x02, 0x04, 0x01, 0x05, 'a', 'b'},
        // Missing subsection length.
        {0x01},
        // Unknown subsection id.
        {0x03, 0x00},
    };

    for (const std::vector<std::uint8_t>& bytes : malformed_sections) {
        ByteCursor cursor(bytes);
        Expected<grammar::DylinkSection> dylink =
            grammar::DylinkSection::parse(cursor);
        EXPECT_FALSE(dylink);
    }
}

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
