#pragma once

#include "framework/program.hpp"

namespace wasptest {

/* The generated include contains one WASP_PROGRAM(name) entry per program in
 * test/meson.build. It is included twice: once to declare the native entry
 * points and once to build the program table. */
#define WASP_PROGRAM(name) extern "C" int wasp_native_##name(void);
#include "program_registry.inc"
#undef WASP_PROGRAM

#define WASP_PROGRAM(name)                                                     \
    ProgramSpec{#name, #name ".wasm", &wasp_native_##name},
inline constexpr ProgramSpec kPrograms[] = {
#include "program_registry.inc"
};
#undef WASP_PROGRAM

} // namespace wasptest
