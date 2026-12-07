# C program test framework

This directory contains the C-based test framework for the interpreter. Test
programs are ordinary, standalone C programs. Each one is compiled twice from
the same source:

- to WebAssembly, which is loaded and executed by WASP;
- to native code, which provides the reference result and the performance
  baseline.

## Test categories

- **Regression tests** (`test/regression/`) execute every program and require
  the WebAssembly result to equal the native C result. They are deterministic
  and do not use timing thresholds.
- **Performance tests** (`test/performance/`) execute the same programs, check
  the same correctness condition, and additionally report the native time and
  interpreter time. Measurements are informational; slow runs never fail a
  test.

The original `Programs.Ackermann` test in `test/src/test.cpp` is kept as-is.

## Layout

```
test/
  framework/
    program.hpp              shared Program loader/runner API
    program.cpp
    program_registry.hpp     generated program table
    program_config.hpp.in    build-directory configuration template
    program_registry.inc.in  generated registry template
  programs/                  standalone C programs
  regression/                GoogleTest regression suite
  performance/               GoogleTest performance suite
  meson.build                builds wasm + native variants and both suites
```

## Running the tests

Build first:

```sh
meson setup build
meson compile -C build
```

Run everything:

```sh
meson test -C build --print-errorlogs
```

Run only one category:

```sh
meson test -C build --suite regression
meson test -C build --suite performance
```

List or filter individual GoogleTest cases directly:

```sh
build/test/wasm-sp-regression-tests --gtest_list_tests
build/test/wasm-sp-regression-tests \
  --gtest_filter='CPrograms/ProgramRegressionTest.WasmMatchesNativeC/ackermann'

build/test/wasm-sp-performance-tests \
  --gtest_filter='CPrograms/ProgramPerformanceTest.ReportsAgainstNativeC/ackermann'
```

`meson test` also accepts GoogleTest arguments after `--test-args`, for
example:

```sh
meson test -C build --suite regression \
  --test-args='--gtest_filter=*ackermann'
```

## Adding a new C program

1. Add a standalone `test/programs/<name>.c` file. It must expose
   `int main(void)` and must not require a C library or host imports. Keep
   helper functions and globals `static` so several native test programs can
   be linked into one test binary.
2. Add one entry to the `test_programs` dictionary in `test/meson.build`:

   ```meson
   test_programs = {
     'ackermann': 'programs/ackermann.c',
     'my_program': 'programs/my_program.c',
   }
   ```

The build then compiles `<name>.wasm`, compiles the same source natively with
`main` renamed, and the generated registry automatically adds the program to
both GoogleTest suites. No C++ registration code is needed.

Only use instructions that have an `action2()` implementation. If a program
reaches an operation without one, the interpreter prints
`<Operation>: action not implemented!` (or `action2 not implemented!`) and
aborts, so the test fails instead of passing silently.

## Execution path

The harness calls `Instance::callRet()`, which dispatches through
`Instance::run()` and therefore through the optimized
`OperationBase::action2()` path. After each run the harness checks
`Instance::usedAction2()` and fails the test if the optimized path was not
used. This prevents a future fallback to the legacy interpreter from producing
false-positive regression results.
