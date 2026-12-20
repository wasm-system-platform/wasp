#pragma once

#include <chrono>
#include <cstdint>
#include <memory>
#include <string>
#include <string_view>

namespace grammar {
class Module;
}

namespace runtime {
class Instance;
}

namespace wasptest {

/* Description of one C program that is built both natively and as WebAssembly.
 *
 * A new program only needs an entry in the `test_programs` dictionary of
 * test/meson.build; the generated registry fills in this structure. */
struct ProgramSpec {
    std::string_view name;
    std::string_view wasm_file;
    int (*native_main)();
};

/* Loads a .wasm module, instantiates it and exposes both the WebAssembly and
 * native versions of the program's main function. */
class Program {
public:
    static std::unique_ptr<Program> load(const ProgramSpec& spec,
                                         std::string& error);

    const ProgramSpec& spec() const { return spec_; }

    std::int32_t runWasm();
    int runNative() const;

    struct Measurement {
        std::int32_t value;
        std::chrono::nanoseconds elapsed;
    };

    Measurement measureWasm();
    Measurement measureNative() const;

private:
    Program(const ProgramSpec& spec, std::shared_ptr<grammar::Module> module,
            std::shared_ptr<runtime::Instance> instance);

    ProgramSpec spec_;
    std::shared_ptr<grammar::Module> module_;
    std::shared_ptr<runtime::Instance> instance_;
};

} // namespace wasptest
