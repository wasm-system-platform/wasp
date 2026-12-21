add_languages('c', native: false, required: true)

wasm_cc = find_program('clang', required: true)

wasm_cflags = [
  '--target=wasm32',
  '-O3',
  '-nostdlib',
  '-Wl,--no-entry',
  '-Wl,--export=main',
  '-Wl,--import-memory',
  '-Wl,-z,stack-size=8388608'
]

# Optional per-program WebAssembly flags, appended after wasm_cflags.
test_program_wasm_flags = {
  'explicit_return': ['-O0'],
  'i32_wrap_i64': ['-O0'],
  'i64_less_equal_signed': ['-O0'],
  'i64_not_equal': ['-O0'],
  'i64_greater_equal_signed': ['-O0'],
  'i64_less_equal_unsigned': ['-O0'],
  'less_equal_signed': ['-O0'],
  'i64_greater_than_signed': ['-O0'],
  'i64_greater_equal_unsigned': ['-O0'],
  'memory_grow': ['-Wl,--max-memory=8585216'],
  'void_call': ['-O1'],
  'bulk_memory': ['-O1'],
  'branch_control': ['-O0'],
  'branch_br_if_not_taken': ['-O1'],
  'branch_discard_if': ['-O1'],
  'branch_signature_probe': ['-O2', '-Wl,--export=probe_signature'],
  'branch_result': ['-O1'],
  'f64_const': ['-O1'],
  'f64_convert_i32_unsigned': ['-O1'],
  'f64_store': ['-O1'],
  'i32_trunc_sat_f64_signed': ['-O1'],
  'f64_convert_i32_signed': ['-O1'],
  'i64_trunc_sat_f64_signed': ['-O1'],
  'f64_convert_i64_signed': ['-O1'],
  'f64_convert_i64_unsigned': ['-O1'],
  'f64_mul': ['-O1'],
  'i32_trunc_sat_f64_unsigned': ['-O1'],
  'f64_neg': ['-O1'],
  'f64_add': ['-O1'],
  'f64_sub': ['-O1'],
  'f64_equal': ['-O1'],
  'f64_div': ['-O1'],
  'f64_greater_than': ['-O1'],
  'f64_greater_equal': ['-O1'],
  'f64_less_equal': ['-O1'],
  'f64_load': ['-O1'],
  'f64_not_equal': ['-O1'],
  'i64_divide_unsigned': ['-O1'],
  'f32_load': ['-O1'],
  'f64_promote_f32': ['-O1'],
  'f64_less_than': ['-O1'],
  'f32_convert_i32_unsigned': ['-O1'],
  'f32_const': ['-O1'],
  'f32_mul': ['-O1'],
  'i64_remainder_unsigned': ['-O1'],
  'f64_reinterpret_i64': ['-O1'],
  'f32_convert_i32_signed': ['-O1'],
  'f64_copysign': ['-O1'],
  'f32_store': ['-O1'],
  'i64_reinterpret_f64': ['-O1'],
  'i32_reinterpret_f32': ['-O1'],
  'f32_reinterpret_i32': ['-O1'],
}

# Every C program is compiled both to WebAssembly and natively. The native
# `main` is renamed so that all programs can be linked into one test binary
# without conflicting with each other or with gtest_main.
test_programs = {
  'ackermann': 'programs/ackermann.c',
  'smoke': 'programs/smoke.c',
  'mul': 'programs/mul.c',
  'sub': 'programs/sub.c',
  'less_than': 'programs/less_than.c',
  'bit_and': 'programs/bit_and.c',
  'shift_left': 'programs/shift_left.c',
  'divide': 'programs/divide.c',
  'load': 'programs/load.c',
  'store': 'programs/store.c',
  'remainder': 'programs/remainder.c',
  'divide_unsigned': 'programs/divide_unsigned.c',
  'remainder_unsigned': 'programs/remainder_unsigned.c',
  'equal': 'programs/equal.c',
  'not_equal': 'programs/not_equal.c',
  'memory_fill': 'programs/memory_fill.c',
  'global_get': 'programs/global_get.c',
  'local_add_const_call': 'programs/local_add_const_call.c',
  'call_type_index': 'programs/call_type_index.c',
  'br_if_block': 'programs/br_if_block.c',
  'local_set_const_branch': 'programs/local_set_const_branch.c',
  'drop': 'programs/drop.c',
  'greater_equal_unsigned': 'programs/greater_equal_unsigned.c',
  'call_indirect': 'programs/call_indirect.c',
  'void_call': 'programs/void_call.c',
  'local_add_const_tee': 'programs/local_add_const_tee.c',
  'less_than_unsigned': 'programs/less_than_unsigned.c',
  'load8_unsigned': 'programs/load8_unsigned.c',
  'store8': 'programs/store8.c',
  'greater_than_unsigned': 'programs/greater_than_unsigned.c',
  'shift_right_unsigned': 'programs/shift_right_unsigned.c',
  'less_equal_unsigned': 'programs/less_equal_unsigned.c',
  'local_add_const': 'programs/local_add_const.c',
  'bit_or': 'programs/bit_or.c',
  'local_add_const_tee_to': 'programs/local_add_const_tee_to.c',
  'memory_copy': 'programs/memory_copy.c',
  'bulk_memory': 'programs/bulk_memory.c',
  'branch_control': 'programs/branch_control.c',
  'branch_br_if_not_taken': 'programs/branch_br_if_not_taken.c',
  'explicit_return': 'programs/explicit_return.c',
  'i64_load': 'programs/i64_load.c',
  'i64_store': 'programs/i64_store.c',
  'i64_sub': 'programs/i64_sub.c',
  'i64_shift_right_signed': 'programs/i64_shift_right_signed.c',
  'i64_xor': 'programs/i64_xor.c',
  'i64_shift_right_unsigned': 'programs/i64_shift_right_unsigned.c',
  'i64_mul': 'programs/i64_mul.c',
  'i64_and': 'programs/i64_and.c',
  'i64_add': 'programs/i64_add.c',
  'i64_less_than_signed': 'programs/i64_less_than_signed.c',
  'greater_than_signed': 'programs/greater_than_signed.c',
  'i64_extend_i32_signed': 'programs/i64_extend_i32_signed.c',
  'i32_wrap_i64': 'programs/i32_wrap_i64.c',
  'shift_right_signed': 'programs/shift_right_signed.c',
  'greater_equal_signed': 'programs/greater_equal_signed.c',
  'bit_xor': 'programs/bit_xor.c',
  'i64_load32_signed': 'programs/i64_load32_signed.c',
  'i64_less_equal_signed': 'programs/i64_less_equal_signed.c',
  'i64_store32': 'programs/i64_store32.c',
  'i64_not_equal': 'programs/i64_not_equal.c',
  'i64_extend_i32_unsigned': 'programs/i64_extend_i32_unsigned.c',
  'load16_unsigned': 'programs/load16_unsigned.c',
  'i32_extend16_signed': 'programs/i32_extend16_signed.c',
  'store16': 'programs/store16.c',
  'i64_greater_equal_signed': 'programs/i64_greater_equal_signed.c',
  'load16_signed': 'programs/load16_signed.c',
  'i64_equal_zero': 'programs/i64_equal_zero.c',
  'i64_less_equal_unsigned': 'programs/i64_less_equal_unsigned.c',
  'memory_grow': 'programs/memory_grow.c',
  'i64_shift_left': 'programs/i64_shift_left.c',
  'i64_greater_than_unsigned': 'programs/i64_greater_than_unsigned.c',
  'i64_less_than_unsigned': 'programs/i64_less_than_unsigned.c',
  'less_equal_signed': 'programs/less_equal_signed.c',
  'i64_greater_than_signed': 'programs/i64_greater_than_signed.c',
  'i64_greater_equal_unsigned': 'programs/i64_greater_equal_unsigned.c',
  'i64_or': 'programs/i64_or.c',
  'rotate_left': 'programs/rotate_left.c',
  'i64_load8_unsigned': 'programs/i64_load8_unsigned.c',
  'load8_signed': 'programs/load8_signed.c',
  'i64_divide_signed': 'programs/i64_divide_signed.c',
  'i64_load16_signed': 'programs/i64_load16_signed.c',
  'i64_store16': 'programs/i64_store16.c',
  'i64_load8_signed': 'programs/i64_load8_signed.c',
  'i64_store8': 'programs/i64_store8.c',
  'i64_load16_unsigned': 'programs/i64_load16_unsigned.c',
  'i64_extend32_signed': 'programs/i64_extend32_signed.c',
  'i32_extend8_signed': 'programs/i32_extend8_signed.c',
  'i64_rotate_left': 'programs/i64_rotate_left.c',
  'i32_popcount': 'programs/i32_popcount.c',
  'local_sub_const_tee_to': 'programs/local_sub_const_tee_to.c',
  'i32_ctz': 'programs/i32_ctz.c',
  'i64_clz': 'programs/i64_clz.c',
  'i64_popcount': 'programs/i64_popcount.c',
  'i64_remainder_signed': 'programs/i64_remainder_signed.c',
  'i32_clz': 'programs/i32_clz.c',
  'local_sub_const': 'programs/local_sub_const.c',
  'local_sub_const_set': 'programs/local_sub_const_set.c',
  'branch_discard_if': 'programs/branch_discard_if.c',
  'branch_signature_probe': 'programs/branch_signature_probe.c',
  'branch_result': 'programs/branch_result.c',
  'f64_const': 'programs/f64_const.c',
  'f64_convert_i32_unsigned': 'programs/f64_convert_i32_unsigned.c',
  'f64_store': 'programs/f64_store.c',
  'i32_trunc_sat_f64_signed': 'programs/i32_trunc_sat_f64_signed.c',
  'f64_convert_i32_signed': 'programs/f64_convert_i32_signed.c',
  'i64_trunc_sat_f64_signed': 'programs/i64_trunc_sat_f64_signed.c',
  'f64_convert_i64_signed': 'programs/f64_convert_i64_signed.c',
  'f64_convert_i64_unsigned': 'programs/f64_convert_i64_unsigned.c',
  'f64_mul': 'programs/f64_mul.c',
  'i32_trunc_sat_f64_unsigned': 'programs/i32_trunc_sat_f64_unsigned.c',
  'f64_neg': 'programs/f64_neg.c',
  'f64_add': 'programs/f64_add.c',
  'f64_sub': 'programs/f64_sub.c',
  'f64_equal': 'programs/f64_equal.c',
  'f64_div': 'programs/f64_div.c',
  'f64_greater_than': 'programs/f64_greater_than.c',
  'f64_greater_equal': 'programs/f64_greater_equal.c',
  'f64_less_equal': 'programs/f64_less_equal.c',
  'f64_load': 'programs/f64_load.c',
  'f64_not_equal': 'programs/f64_not_equal.c',
  'i64_divide_unsigned': 'programs/i64_divide_unsigned.c',
  'f32_load': 'programs/f32_load.c',
  'f64_promote_f32': 'programs/f64_promote_f32.c',
  'f64_less_than': 'programs/f64_less_than.c',
  'f32_convert_i32_unsigned': 'programs/f32_convert_i32_unsigned.c',
  'f32_const': 'programs/f32_const.c',
  'f32_mul': 'programs/f32_mul.c',
  'i64_remainder_unsigned': 'programs/i64_remainder_unsigned.c',
  'f64_reinterpret_i64': 'programs/f64_reinterpret_i64.c',
  'f32_convert_i32_signed': 'programs/f32_convert_i32_signed.c',
  'f64_copysign': 'programs/f64_copysign.c',
  'f32_store': 'programs/f32_store.c',
  'i64_reinterpret_f64': 'programs/i64_reinterpret_f64.c',
  'i32_reinterpret_f32': 'programs/i32_reinterpret_f32.c',
  'f32_reinterpret_i32': 'programs/f32_reinterpret_i32.c',
}

# Programs that intentionally trap are not part of the result-comparison
# registry. Their regression tests run them in a child process instead.
trap_programs = {
  'unreachable': 'programs/unreachable.c',
}

# ABI programs are standalone WebAssembly modules that exercise WASP-specific
# host interfaces. They are not linked natively and are not part of the
# result-comparison program registry.
abi_programs = {
  'abi_mmu': 'abi/programs/mmu.c',
  'abi_interrupt': 'abi/programs/interrupt.c',
  'abi_i64_store': 'abi/programs/i64_store.c',
  'abi_process_switch': 'abi/programs/process_switch.c',
  'abi_process_child': 'abi/programs/process_child.c',
  'abi_page_fault': 'abi/programs/page_fault.c',
  'abi_page_fault_child': 'abi/programs/page_fault_child.c',
  'abi_store16': 'abi/programs/store16.c',
  'abi_load64': 'abi/programs/load64.c',
  'abi_load16_u': 'abi/programs/load16u.c',
  'abi_process_resume': 'abi/programs/process_resume.c',
  'abi_process_resume_child': 'abi/programs/process_resume_child.c',
  'abi_userspace_interrupt': 'abi/programs/userspace_interrupt.c',
  'abi_userspace_interrupt_child':
    'abi/programs/userspace_interrupt_child.c',
  'abi_load8_s': 'abi/programs/load8s.c',
  'abi_signal': 'abi/programs/signal.c',
  'abi_signal_child': 'abi/programs/signal_child.c',
  'abi_checkpoint': 'abi/programs/checkpoint.c',
  'abi_checkpoint_child': 'abi/programs/checkpoint_child.c',
  'abi_store32': 'abi/programs/store32.c',
  'abi_context_switch': 'abi/programs/context_switch.c',
}

abi_cflags = [
  '--target=wasm32',
  '-O1',
  '-nostdlib',
  '-Wl,--no-entry',
  '-Wl,--import-memory',
  '-Wl,-z,stack-size=65536',
  '-Wl,--initial-memory=2097152',
]

program_declarations = ''
program_targets = []
native_programs = []

foreach name, source : trap_programs
  program_targets += custom_target(
    name + '_wasm',
    input: files(source),
    output: name + '.wasm',
    command: [wasm_cc, wasm_cflags, '-o', '@OUTPUT@', '@INPUT@'],
    build_by_default: true,
  )
endforeach

foreach name, source : abi_programs
  program_targets += custom_target(
    name + '_wasm',
    input: files(source),
    output: name + '.wasm',
    command: [wasm_cc, abi_cflags, '-o', '@OUTPUT@', '@INPUT@'],
    build_by_default: true,
  )
endforeach

foreach name, source : test_programs
  extra_wasm_cflags = []
  if name in test_program_wasm_flags
    extra_wasm_cflags = test_program_wasm_flags[name]
  endif

  program_targets += custom_target(
    name + '_wasm',
    input: files(source),
    output: name + '.wasm',
    command: [wasm_cc, wasm_cflags, extra_wasm_cflags, '-o', '@OUTPUT@', '@INPUT@'],
    build_by_default: true,
  )

  native_programs += static_library(
    name + '_native',
    sources: source,
    c_args: ['-Dmain=wasp_native_' + name],
  )

  program_declarations += 'WASP_PROGRAM(' + name + ')\n'
endforeach

test_config = configuration_data()
test_config.set('WASP_TEST_PROGRAM_DIR', meson.current_build_dir())
test_config.set('WASP_PROGRAM_DECLARATIONS', program_declarations)

configure_file(
  input: 'framework/program_config.hpp.in',
  output: 'test_config.hpp',
  configuration: test_config,
)

configure_file(
  input: 'framework/program_registry.inc.in',
  output: 'program_registry.inc',
  configuration: test_config,
)

gtest = subproject('gtest')
gtest_dep = gtest.get_variable('gtest_dep')
gtest_main_dep = gtest.get_variable('gtest_main_dep')
gmock_dep = gtest.get_variable('gmock_dep')

test_include = include_directories('.')

harness_lib = static_library(
  'wasm-test-harness',
  sources: 'framework/program.cpp',
  dependencies: [sp_dep],
  include_directories: test_include,
)

harness_dep = declare_dependency(
  link_with: harness_lib,
  dependencies: [sp_dep],
  include_directories: test_include,
)

regression_exe = executable(
  'wasm-sp-regression-tests',
  sources: 'regression/regression_test.cpp',
  dependencies: [gtest_dep, gtest_main_dep, harness_dep],
  link_with: native_programs,
)

test(
  'C program regression tests',
  regression_exe,
  suite: 'regression',
)

performance_exe = executable(
  'wasm-sp-performance-tests',
  sources: 'performance/performance_test.cpp',
  dependencies: [gtest_dep, gtest_main_dep, harness_dep],
  link_with: native_programs,
)

test(
  'C program performance tests',
  performance_exe,
  suite: 'performance',
)

abi_exe = executable(
  'wasm-sp-abi-tests',
  sources: 'abi/abi_test.cpp',
  dependencies: [gtest_dep, gtest_main_dep, sp_dep],
  include_directories: test_include,
)

test(
  'ABI tests',
  abi_exe,
  suite: 'abi',
)


# Dynamic linking test modules.
wasp_clang = find_program(get_option('wasp_clang'), required: true)
wasp_objdump = find_program(get_option('wasp_objdump'), required: true)
wasp_sysroot = get_option('wasp_sysroot')
wasp_include = join_paths(wasp_sysroot, 'usr', 'include')
wasp_resource_dir = join_paths(wasp_sysroot, 'usr')

dynamic_common_cflags = [
  '--target=wasm32-unknown-unknown',
  '--sysroot=' + wasp_sysroot,
  '-isystem' + wasp_include,
  '-resource-dir=' + wasp_resource_dir,
  '-D__linux__',
  '-O1',
  '-fPIC',
  '-fvisibility=default',
  '-fno-builtin',
  '-nostdlib',
]

dynamic_link_flags = [
  '-Wl,--import-memory',
  '-Wl,--import-table',
  '-Wl,-z,stack-size=16777216',
]

libminc_so = custom_target(
  'libminc_so',
  input: files('dynamic/programs/libminc.c'),
  output: 'libminc.so',
  command: [
    wasp_clang,
    dynamic_common_cflags,
    dynamic_link_flags,
    '-shared',
    '-o', '@OUTPUT@',
    '@INPUT@',
  ],
  build_by_default: true,
)

dynamic_exec_wasm = custom_target(
  'dynamic_exec_wasm',
  input: files('dynamic/programs/dynamic_exec.c'),
  output: 'dynamic_exec.wasm',
  command: [
    wasp_clang,
    dynamic_common_cflags,
    '-Wl,-Bdynamic',
    dynamic_link_flags,
    '-Wl,--export=__stack_pointer',
    '@INPUT@',
    '-L' + meson.current_build_dir(),
    '-lminc',
    '-o', '@OUTPUT@',
  ],
  depends: libminc_so,
  build_by_default: true,
)

dynamic_config = configuration_data()
dynamic_config.set(
  'WASP_DYNAMIC_LIB_PATH',
  join_paths(meson.current_build_dir(), 'libminc.so'),
)
dynamic_config.set(
  'WASP_DYNAMIC_EXE_PATH',
  join_paths(meson.current_build_dir(), 'dynamic_exec.wasm'),
)
dynamic_config.set(
  'WASP_DYNAMIC_HOST_KERNEL_PATH',
  join_paths(meson.current_build_dir(), 'abi_process_switch.wasm'),
)
dynamic_config.set('WASP_WASM_OBJDUMP', wasp_objdump.full_path())

configure_file(
  input: 'dynamic/dynamic_config.hpp.in',
  output: 'dynamic_config.hpp',
  configuration: dynamic_config,
)

dynamic_exe = executable(
  'wasm-sp-dynamic-tests',
  sources: 'dynamic/dynamic_test.cpp',
  dependencies: [gtest_dep, gtest_main_dep, sp_dep],
  include_directories: test_include,
)

test(
  'Dynamic module validation',
  dynamic_exe,
  args: ['--gtest_filter=DynamicModuleValidation.*'],
  suite: 'dynamic',
)

test(
  'Dynamic runtime execution',
  dynamic_exe,
  args: ['--gtest_filter=DynamicExecution.*'],
  suite: 'dynamic',
)

# Keep the original Ackermann test and benchmark untouched.
test_exe = executable(
  'wasm-sp-testsuite',
  sources: 'src/test.cpp',
  dependencies: [gtest_dep, gtest_main_dep, sp_dep],
)

test('GTest Testsuite', test_exe)
