#include <gtest/gtest.h>

#include <algorithm>
#include <cstdint>
#include <cstdio>
#include <fstream>
#include <iterator>
#include <memory>
#include <span>
#include <string>
#include <vector>

#include "dynamic_config.hpp"
#include "runtime/kernel.hpp"
#include "runtime/process_manager.hpp"

namespace wasptest {
namespace {

constexpr char kExpectedOutput[] = "libminc: hello from shared library\n"
                                   "dynamic_exec: PASS\n";

std::vector<std::uint8_t> readFile(const std::string& path) {
    std::ifstream file(path, std::ios::binary);
    return std::vector<std::uint8_t>(std::istreambuf_iterator<char>(file),
                                     std::istreambuf_iterator<char>());
}

std::string shellQuote(const std::string& value) {
    std::string quoted = "'";
    for (char c : value) {
        if (c == '\'')
            quoted += "'\\''";
        else
            quoted += c;
    }
    quoted += "'";
    return quoted;
}

std::string objdumpModule(const std::string& path) {
    const std::string command =
        std::string(WASP_WASM_OBJDUMP) + " -x " + shellQuote(path) + " 2>&1";
    FILE* pipe = popen(command.c_str(), "r");
    if (!pipe)
        return {};

    std::string output;
    char buffer[512];
    while (std::fgets(buffer, sizeof(buffer), pipe) != nullptr)
        output += buffer;

    const int status = pclose(pipe);
    if (status != 0)
        return {};
    return output;
}

bool hasText(const std::vector<std::uint8_t>& bytes, const std::string& text) {
    return std::search(bytes.begin(), bytes.end(), text.begin(), text.end()) !=
           bytes.end();
}

bool hasLineStartingWithAll(const std::string& output, const std::string& start,
                            const std::string& required) {
    size_t pos = 0;
    while (pos < output.size()) {
        const size_t end = output.find('\n', pos);
        const std::string line =
            output.substr(pos, end == std::string::npos ? end : end - pos);
        if (line.rfind(start, 0) == 0 &&
            line.find(required) != std::string::npos)
            return true;
        if (end == std::string::npos)
            break;
        pos = end + 1;
    }
    return false;
}

bool hasUnexpectedFunctionImport(const std::string& output,
                                 const std::string& allowed_prefix) {
    size_t pos = 0;
    while (pos < output.size()) {
        const size_t end = output.find('\n', pos);
        const std::string line =
            output.substr(pos, end == std::string::npos ? end : end - pos);
        if (line.rfind(" - func[", 0) == 0 &&
            line.find("<-") != std::string::npos &&
            line.find(allowed_prefix) == std::string::npos)
            return true;
        if (end == std::string::npos)
            break;
        pos = end + 1;
    }
    return false;
}

TEST(DynamicModuleValidation, LibraryMetadata) {
    const std::vector<std::uint8_t> bytes = readFile(WASP_DYNAMIC_LIB_PATH);
    ASSERT_FALSE(bytes.empty());
    EXPECT_GE(bytes.size(), 4u);
    EXPECT_EQ(0x00, bytes[0]);
    EXPECT_EQ(0x61, bytes[1]);
    EXPECT_EQ(0x73, bytes[2]);
    EXPECT_EQ(0x6d, bytes[3]);

    const std::string output = objdumpModule(WASP_DYNAMIC_LIB_PATH);
    ASSERT_FALSE(output.empty());

    EXPECT_NE(std::string::npos, output.find("name: \"dylink.0\""));
    EXPECT_NE(std::string::npos, output.find("mem_size"));
    EXPECT_NE(std::string::npos, output.find("mem_p2align"));
    EXPECT_NE(std::string::npos, output.find("table_size"));
    EXPECT_NE(std::string::npos, output.find("table_p2align"));

    EXPECT_NE(std::string::npos, output.find("<- env.memory"));
    EXPECT_NE(std::string::npos,
              output.find("<- env.__indirect_function_table"));
    EXPECT_NE(std::string::npos, output.find("<- env.__memory_base"));
    EXPECT_NE(std::string::npos, output.find("<- sys.call"));

    EXPECT_NE(std::string::npos, output.find("<minc_add> -> \"minc_add\""));
    EXPECT_NE(std::string::npos, output.find("<minc_sub> -> \"minc_sub\""));
    EXPECT_NE(std::string::npos, output.find("<minc_mul> -> \"minc_mul\""));
    EXPECT_NE(std::string::npos,
              output.find("<minc_get_state> -> \"minc_get_state\""));
    EXPECT_NE(std::string::npos,
              output.find("<minc_set_state> -> \"minc_set_state\""));
    EXPECT_NE(std::string::npos,
              output.find("<minc_map_memory> -> \"minc_map_memory\""));
    EXPECT_NE(std::string::npos, output.find("<minc_print> -> \"minc_print\""));
    EXPECT_NE(std::string::npos,
              output.find("<minc_call_callback> -> \"minc_call_callback\""));
    EXPECT_NE(std::string::npos,
              output.find("<_initialize> -> \"_initialize\""));
    EXPECT_NE(std::string::npos, output.find("Data[1]"));
    EXPECT_NE(std::string::npos, output.find("<env.__memory_base>"));
    EXPECT_NE(std::string::npos, output.find("1100 0000"));

    EXPECT_FALSE(hasUnexpectedFunctionImport(output, "<- sys."));
}

TEST(DynamicModuleValidation, ExecutableMetadata) {
    const std::vector<std::uint8_t> bytes = readFile(WASP_DYNAMIC_EXE_PATH);
    ASSERT_FALSE(bytes.empty());
    EXPECT_GE(bytes.size(), 4u);
    EXPECT_EQ(0x00, bytes[0]);
    EXPECT_EQ(0x61, bytes[1]);
    EXPECT_EQ(0x73, bytes[2]);
    EXPECT_EQ(0x6d, bytes[3]);

    const std::string output = objdumpModule(WASP_DYNAMIC_EXE_PATH);
    ASSERT_FALSE(output.empty());

    EXPECT_NE(std::string::npos, output.find("name: \"dylink.0\""));
    EXPECT_NE(std::string::npos, output.find("needed_dynlibs[1]"));
    EXPECT_NE(std::string::npos, output.find("libminc.so"));
    EXPECT_NE(std::string::npos, output.find("table_size"));
    EXPECT_NE(std::string::npos, output.find("<- env.memory"));
    EXPECT_NE(std::string::npos,
              output.find("<- env.__indirect_function_table"));

    EXPECT_TRUE(hasLineStartingWithAll(output, " - func[", "<- env.minc_add"));
    EXPECT_TRUE(hasLineStartingWithAll(output, " - func[", "<- env.minc_sub"));
    EXPECT_TRUE(hasLineStartingWithAll(output, " - func[", "<- env.minc_mul"));
    EXPECT_TRUE(
        hasLineStartingWithAll(output, " - func[", "<- env.minc_get_state"));
    EXPECT_TRUE(
        hasLineStartingWithAll(output, " - func[", "<- env.minc_set_state"));
    EXPECT_TRUE(
        hasLineStartingWithAll(output, " - func[", "<- env.minc_map_memory"));
    EXPECT_TRUE(
        hasLineStartingWithAll(output, " - func[", "<- env.minc_print"));
    EXPECT_TRUE(hasLineStartingWithAll(output, " - func[",
                                       "<- env.minc_call_callback"));

    EXPECT_NE(std::string::npos, output.find("-> \"__stack_pointer\""));
    EXPECT_NE(std::string::npos, output.find("-> \"_start\""));
    EXPECT_NE(std::string::npos, output.find("-> \"dynamic_callback\""));
    EXPECT_NE(std::string::npos, output.find("<__stack_pointer>"));
    EXPECT_NE(std::string::npos, output.find("ref.func:"));
    EXPECT_NE(std::string::npos, output.find("<dynamic_callback>"));
    EXPECT_NE(std::string::npos, output.find("Data[1]"));

    EXPECT_FALSE(hasUnexpectedFunctionImport(output, "<- env.minc_"));

    EXPECT_TRUE(hasText(bytes, "libminc: hello from shared library\n"));
    EXPECT_TRUE(hasText(bytes, "dynamic_exec: PASS\n"));
    EXPECT_TRUE(hasText(bytes, "dynamic_exec: FAIL\n"));
}

TEST(DynamicExecution, RunsSharedLibraryScenario) {
    std::vector<std::uint8_t> executable = readFile(WASP_DYNAMIC_EXE_PATH);
    ASSERT_FALSE(executable.empty());

    Expected<std::shared_ptr<runtime::Kernel>> kernel =
        runtime::Kernel::create(WASP_DYNAMIC_HOST_KERNEL_PATH);
    ASSERT_TRUE(kernel) << kernel.error().toString();

    runtime::ProcessManager& manager = (*kernel)->getProcessManager();
    std::span<const std::uint8_t> executable_span(executable);
    std::uint32_t pid = 0;

    const Errno result = manager.createProcess(**kernel, executable_span, pid);
    if (result != Errno::success) {
        FAIL() << "dynamic module loading failed before execution; expected "
                  "output:\n"
               << kExpectedOutput;
    }

    /* Dynamic execution/output capture is enabled with the loader. */
    FAIL() << "dynamic execution verification is not implemented yet; "
              "expected output:\n"
           << kExpectedOutput;
}

} // namespace
} // namespace wasptest
