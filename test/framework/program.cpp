#include "framework/program.hpp"

#include <fstream>
#include <stdexcept>
#include <utility>
#include <vector>

#include "grammar/module.hpp"
#include "runtime/instance.hpp"
#include "test_config.hpp"
#include "util/byte_cursor.hpp"

namespace wasptest {

namespace {

std::vector<std::uint8_t> readFile(const std::string& path) {
    std::ifstream file(path, std::ios::binary | std::ios::ate);
    if (!file)
        throw std::runtime_error("cannot open WebAssembly program: " + path);

    const std::ifstream::pos_type size = file.tellg();
    if (size < 0)
        throw std::runtime_error("cannot determine size of: " + path);

    file.seekg(0, std::ios::beg);
    if (!file)
        throw std::runtime_error("cannot seek in: " + path);

    std::vector<std::uint8_t> bytes(static_cast<std::size_t>(size));
    file.read(reinterpret_cast<char*>(bytes.data()),
              static_cast<std::streamsize>(bytes.size()));
    if (!file)
        throw std::runtime_error("cannot read: " + path);

    return bytes;
}

} // namespace

Program::Program(const ProgramSpec& spec,
                 std::shared_ptr<grammar::Module> module,
                 std::shared_ptr<runtime::Instance> instance)
    : spec_(spec), module_(std::move(module)), instance_(std::move(instance)) {}

std::unique_ptr<Program> Program::load(const ProgramSpec& spec,
                                       std::string& error) {
    try {
        const std::string path = std::string(WASP_TEST_PROGRAM_DIR) + "/" +
                                 std::string(spec.wasm_file);

        const std::vector<std::uint8_t> bytes = readFile(path);
        ByteCursor cursor(bytes);

        Expected<grammar::Module> module = grammar::Module::parse(cursor);
        if (!module) {
            error = module.error().toString();
            return nullptr;
        }

        auto shared_module =
            std::make_shared<grammar::Module>(std::move(*module));

        Expected<std::shared_ptr<runtime::Instance>> instance =
            runtime::Instance::create(*shared_module, {});
        if (!instance) {
            error = instance.error().toString();
            return nullptr;
        }

        return std::unique_ptr<Program>(
            new Program(spec, std::move(shared_module), std::move(*instance)));
    } catch (const std::exception& e) {
        error = e.what();
        return nullptr;
    }
}

std::int32_t Program::runWasm() {
    Expected<std::int32_t> result = instance_->callRet("main", 0, 0);
    if (!result)
        throw std::runtime_error(result.error().toString());

    /* The test suite must execute the optimized dispatcher. If this ever
     * starts falling back to the legacy interpreter, fail loudly instead of
     * reporting a false positive. */
    if (!instance_->usedAction2())
        throw std::runtime_error(
            "WebAssembly program did not run through action2()");

    return *result;
}

int Program::runNative() const { return spec_.native_main(); }

Program::Measurement Program::measureWasm() {
    const auto start = std::chrono::steady_clock::now();
    const std::int32_t value = runWasm();
    const auto end = std::chrono::steady_clock::now();

    return {value,
            std::chrono::duration_cast<std::chrono::nanoseconds>(end - start)};
}

Program::Measurement Program::measureNative() const {
    const auto start = std::chrono::steady_clock::now();
    const int value = runNative();
    const auto end = std::chrono::steady_clock::now();

    return {value,
            std::chrono::duration_cast<std::chrono::nanoseconds>(end - start)};
}

} // namespace wasptest
