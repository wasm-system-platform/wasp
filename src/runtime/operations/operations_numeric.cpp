#include <cmath>

#include "runtime/context.hpp"
#include "runtime/instance.hpp"
#include "runtime/operations/operations_numeric.hpp"
#include "runtime/operations/operations_numeric_impl.hpp"

namespace runtime::operations {

/************************/
/* Numeric Instructions */
/************************/

Expected<Continuation> I32Const::eval(Context& context) const {
    Stack& stack = context.getStack();
    Value* stack_pointer = const_cast<Value*>(stack.data()) + stack.size();
    stack_pointer[0] = value_;
    stack.resize(stack.size() + 1);
    context.setStackPointer(stack_pointer + 1);
    return next_;
}

Continuation2 I32Const::action2(Instance& instance,
                                Value* stack_pointer) const {
    TRACE_VERBOSE(
        "[{:3}] {}: i32.const {}: () -> ({})",
        instance.getActiveContext().getEpilogues().size(),
        instance.getGlobalState().getDebugInfo().getFormattedLocation(addr_),
        value_, value_);

    stack_pointer[0] = value_;
    return {next_, stack_pointer + 1};
}

I64Const::I64Const(const grammar::I64Const& i64_const)
    : i_(i64_const.getVal()) {}

Continuation I64Const::action(Instance& instance) {
    instance.getActiveContext().pushI64(i_);
    return next_;
}

Continuation2 I64Const::action2(Instance& instance,
                                Value* stack_pointer) const {
    TRACE("[{:3}] {}: i64.const {}: () -> ({})",
          instance.getActiveContext().getEpilogues().size(),
          getFormattedAddress(instance), i_, i_);

    stack_pointer[0] = i_;
    return {next_, stack_pointer + 1};
}

F32Const::F32Const(const grammar::F32Const& f32_const)
    : f_(f32_const.getVal()) {}

Continuation F32Const::action(Instance& instance) {
    instance.getActiveContext().push(f_);
    return next_;
}

Continuation2 F32Const::action2(Instance& instance,
                                Value* stack_pointer) const {
    TRACE("[{:3}] {}: f32.const {}: () -> ({})",
          instance.getActiveContext().getEpilogues().size(),
          getFormattedAddress(instance), f_, f_);

    stack_pointer[0] = f_;
    return {next_, stack_pointer + 1};
}

F64Const::F64Const(const grammar::F64Const& f64_const)
    : f_(f64_const.getVal()) {}

Continuation F64Const::action(Instance& instance) {
    instance.getActiveContext().push(f_);
    return next_;
}

Continuation2 F64Const::action2(Instance& instance,
                                Value* stack_pointer) const {
    TRACE("[{:3}] {}: f64.const {}: () -> ({})",
          instance.getActiveContext().getEpilogues().size(),
          getFormattedAddress(instance), f_, f_);

    stack_pointer[0] = f_;
    return {next_, stack_pointer + 1};
}

Continuation2 F64PromoteF32::action2(Instance& instance,
                                     Value* stack_pointer) const {
    const double result = static_cast<double>(stack_pointer[-1].f32);

    TRACE_VERBOSE("[{:3}] {}: f64.promote_f32: ({}) -> ({})",
                  instance.getActiveContext().getEpilogues().size(),
                  getFormattedAddress(instance), stack_pointer[-1].f32, result);

    stack_pointer[-1] = result;
    return {next_, stack_pointer};
}

Continuation2 F64LessThan::action2(Instance& instance,
                                   Value* stack_pointer) const {
    const int32_t result = stack_pointer[-2].f64 < stack_pointer[-1].f64;

    TRACE("[{:3}] {}: f64.lt: ({}, {}) -> {}",
          instance.getActiveContext().getEpilogues().size(),
          getFormattedAddress(instance), stack_pointer[-2].f64,
          stack_pointer[-1].f64, result);

    stack_pointer[-2] = result;
    return {next_, stack_pointer - 1};
}

Continuation2 F64NotEqual::action2(Instance& instance,
                                   Value* stack_pointer) const {
    const int32_t result = stack_pointer[-2].f64 != stack_pointer[-1].f64;

    TRACE("[{:3}] {}: f64.ne: ({}, {}) -> {}",
          instance.getActiveContext().getEpilogues().size(),
          getFormattedAddress(instance), stack_pointer[-2].f64,
          stack_pointer[-1].f64, result);

    stack_pointer[-2] = result;
    return {next_, stack_pointer - 1};
}

Continuation2 F64LessEqual::action2(Instance& instance,
                                    Value* stack_pointer) const {
    const int32_t result = stack_pointer[-2].f64 <= stack_pointer[-1].f64;

    TRACE("[{:3}] {}: f64.le: ({}, {}) -> {}",
          instance.getActiveContext().getEpilogues().size(),
          getFormattedAddress(instance), stack_pointer[-2].f64,
          stack_pointer[-1].f64, result);

    stack_pointer[-2] = result;
    return {next_, stack_pointer - 1};
}

Continuation2 F64GreaterEqual::action2(Instance& instance,
                                       Value* stack_pointer) const {
    const int32_t result = stack_pointer[-2].f64 >= stack_pointer[-1].f64;

    TRACE("[{:3}] {}: f64.ge: ({}, {}) -> {}",
          instance.getActiveContext().getEpilogues().size(),
          getFormattedAddress(instance), stack_pointer[-2].f64,
          stack_pointer[-1].f64, result);

    stack_pointer[-2] = result;
    return {next_, stack_pointer - 1};
}

Continuation2 F64GreaterThan::action2(Instance& instance,
                                      Value* stack_pointer) const {
    const int32_t result = stack_pointer[-2].f64 > stack_pointer[-1].f64;

    TRACE("[{:3}] {}: f64.gt: ({}, {}) -> {}",
          instance.getActiveContext().getEpilogues().size(),
          getFormattedAddress(instance), stack_pointer[-2].f64,
          stack_pointer[-1].f64, result);

    stack_pointer[-2] = result;
    return {next_, stack_pointer - 1};
}

Continuation2 F64Div::action2(Instance& instance, Value* stack_pointer) const {
    const double result = stack_pointer[-2].f64 / stack_pointer[-1].f64;

    TRACE("[{:3}] {}: f64.div: ({}, {}) -> {}",
          instance.getActiveContext().getEpilogues().size(),
          getFormattedAddress(instance), stack_pointer[-2].f64,
          stack_pointer[-1].f64, result);

    stack_pointer[-2] = result;
    return {next_, stack_pointer - 1};
}

Continuation2 F64Equal::action2(Instance& instance,
                                Value* stack_pointer) const {
    const int32_t result = stack_pointer[-2].f64 == stack_pointer[-1].f64;

    TRACE("[{:3}] {}: f64.eq: ({}, {}) -> {}",
          instance.getActiveContext().getEpilogues().size(),
          getFormattedAddress(instance), stack_pointer[-2].f64,
          stack_pointer[-1].f64, result);

    stack_pointer[-2] = result;
    return {next_, stack_pointer - 1};
}

Continuation2 F64Sub::action2(Instance& instance, Value* stack_pointer) const {
    const double result = stack_pointer[-2].f64 - stack_pointer[-1].f64;

    TRACE("[{:3}] {}: f64.sub: ({}, {}) -> {}",
          instance.getActiveContext().getEpilogues().size(),
          getFormattedAddress(instance), stack_pointer[-2].f64,
          stack_pointer[-1].f64, result);

    stack_pointer[-2] = result;
    return {next_, stack_pointer - 1};
}

Continuation2 F64Add::action2(Instance& instance, Value* stack_pointer) const {
    const double result = stack_pointer[-2].f64 + stack_pointer[-1].f64;

    TRACE("[{:3}] {}: f64.add: ({}, {}) -> {}",
          instance.getActiveContext().getEpilogues().size(),
          getFormattedAddress(instance), stack_pointer[-2].f64,
          stack_pointer[-1].f64, result);

    stack_pointer[-2] = result;
    return {next_, stack_pointer - 1};
}

Continuation2 F64Neg::action2(Instance& instance, Value* stack_pointer) const {
    const double result = -stack_pointer[-1].f64;

    TRACE_VERBOSE("[{:3}] {}: f64.neg: ({}) -> ({})",
                  instance.getActiveContext().getEpilogues().size(),
                  getFormattedAddress(instance), stack_pointer[-1].f64, result);

    stack_pointer[-1] = result;
    return {next_, stack_pointer};
}

Continuation2 F32ReinterpretI32::action2(Instance& instance,
                                         Value* stack_pointer) const {
    const int32_t bits = stack_pointer[-1].i32;
    const float result = std::bit_cast<float>(bits);

    TRACE_VERBOSE("[{:3}] {}: f32.reinterpret_i32: ({}) -> ({})",
                  instance.getActiveContext().getEpilogues().size(),
                  getFormattedAddress(instance), bits, result);

    stack_pointer[-1] = result;
    return {next_, stack_pointer};
}

Continuation2 I32ReinterpretF32::action2(Instance& instance,
                                         Value* stack_pointer) const {
    const float value = stack_pointer[-1].f32;
    const int32_t result = std::bit_cast<int32_t>(value);

    TRACE_VERBOSE("[{:3}] {}: i32.reinterpret_f32: ({}) -> ({})",
                  instance.getActiveContext().getEpilogues().size(),
                  getFormattedAddress(instance), value, result);

    stack_pointer[-1] = result;
    return {next_, stack_pointer};
}

Continuation2 I64ReinterpretF64::action2(Instance& instance,
                                         Value* stack_pointer) const {
    const double value = stack_pointer[-1].f64;
    const int64_t result = std::bit_cast<int64_t>(value);

    TRACE_VERBOSE("[{:3}] {}: i64.reinterpret_f64: ({}) -> ({})",
                  instance.getActiveContext().getEpilogues().size(),
                  getFormattedAddress(instance), value, result);

    stack_pointer[-1] = result;
    return {next_, stack_pointer};
}

Continuation2 F64CopySign::action2(Instance& instance,
                                   Value* stack_pointer) const {
    const double result =
        std::copysign(stack_pointer[-2].f64, stack_pointer[-1].f64);

    TRACE("[{:3}] {}: f64.copysign: ({}, {}) -> {}",
          instance.getActiveContext().getEpilogues().size(),
          getFormattedAddress(instance), stack_pointer[-2].f64,
          stack_pointer[-1].f64, result);

    stack_pointer[-2] = result;
    return {next_, stack_pointer - 1};
}

Continuation2 F64ReinterpretI64::action2(Instance& instance,
                                         Value* stack_pointer) const {
    const int64_t bits = stack_pointer[-1].i64;
    const double result = std::bit_cast<double>(bits);

    TRACE_VERBOSE("[{:3}] {}: f64.reinterpret_i64: ({}) -> ({})",
                  instance.getActiveContext().getEpilogues().size(),
                  getFormattedAddress(instance), bits, result);

    stack_pointer[-1] = result;
    return {next_, stack_pointer};
}

Continuation2 F32Mul::action2(Instance& instance, Value* stack_pointer) const {
    const float result = stack_pointer[-2].f32 * stack_pointer[-1].f32;

    TRACE("[{:3}] {}: f32.mul: ({}, {}) -> {}",
          instance.getActiveContext().getEpilogues().size(),
          getFormattedAddress(instance), stack_pointer[-2].f32,
          stack_pointer[-1].f32, result);

    stack_pointer[-2] = result;
    return {next_, stack_pointer - 1};
}

Continuation2 F64Mul::action2(Instance& instance, Value* stack_pointer) const {
    const double result = stack_pointer[-2].f64 * stack_pointer[-1].f64;

    TRACE("[{:3}] {}: f64.mul: ({}, {}) -> {}",
          instance.getActiveContext().getEpilogues().size(),
          getFormattedAddress(instance), stack_pointer[-2].f64,
          stack_pointer[-1].f64, result);

    stack_pointer[-2] = result;
    return {next_, stack_pointer - 1};
}

Continuation2 F64ConvertI64Unsigned::action2(Instance& instance,
                                             Value* stack_pointer) const {
    const uint64_t value = static_cast<uint64_t>(stack_pointer[-1].i64);
    const double result = static_cast<double>(value);

    TRACE_VERBOSE("[{:3}] {}: f64.convert_i64_u: ({}) -> ({})",
                  instance.getActiveContext().getEpilogues().size(),
                  getFormattedAddress(instance), value, result);

    stack_pointer[-1] = result;
    return {next_, stack_pointer};
}

Continuation2 F32ConvertI32Signed::action2(Instance& instance,
                                           Value* stack_pointer) const {
    const int32_t value = stack_pointer[-1].i32;
    const float result = static_cast<float>(value);

    TRACE_VERBOSE("[{:3}] {}: f32.convert_i32_s: ({}) -> ({})",
                  instance.getActiveContext().getEpilogues().size(),
                  getFormattedAddress(instance), value, result);

    stack_pointer[-1] = result;
    return {next_, stack_pointer};
}

Continuation2 F32ConvertI32Unsigned::action2(Instance& instance,
                                             Value* stack_pointer) const {
    const uint32_t value = static_cast<uint32_t>(stack_pointer[-1].i32);
    const float result = static_cast<float>(value);

    TRACE_VERBOSE("[{:3}] {}: f32.convert_i32_u: ({}) -> ({})",
                  instance.getActiveContext().getEpilogues().size(),
                  getFormattedAddress(instance), value, result);

    stack_pointer[-1] = result;
    return {next_, stack_pointer};
}

Continuation2 F64ConvertI64Signed::action2(Instance& instance,
                                           Value* stack_pointer) const {
    const int64_t value = stack_pointer[-1].i64;
    const double result = static_cast<double>(value);

    TRACE_VERBOSE("[{:3}] {}: f64.convert_i64_s: ({}) -> ({})",
                  instance.getActiveContext().getEpilogues().size(),
                  getFormattedAddress(instance), value, result);

    stack_pointer[-1] = result;
    return {next_, stack_pointer};
}

Continuation2
I32TruncateSaturateF64Unsigned::action2(Instance& instance,
                                        Value* stack_pointer) const {
    const double value = stack_pointer[-1].f64;

    uint32_t result;
    if (std::isnan(value) || value <= 0.0) {
        result = 0;
    } else if (value >=
               static_cast<double>(std::numeric_limits<uint32_t>::max()) +
                   1.0) {
        result = std::numeric_limits<uint32_t>::max();
    } else {
        result = static_cast<uint32_t>(value);
    }

    TRACE("[{:3}] {}: i32.trunc_sat_f64_u: ({}) -> ({})",
          instance.getActiveContext().getEpilogues().size(),
          getFormattedAddress(instance), value, result);

    stack_pointer[-1] = static_cast<int32_t>(result);
    return {next_, stack_pointer};
}

Continuation2
I64TruncateSaturateF64Signed::action2(Instance& instance,
                                      Value* stack_pointer) const {
    const double value = stack_pointer[-1].f64;

    int64_t result;
    if (std::isnan(value)) {
        result = 0;
    } else if (value <= -9223372036854775808.0) {
        result = std::numeric_limits<int64_t>::min();
    } else if (value >= 9223372036854775808.0) {
        result = std::numeric_limits<int64_t>::max();
    } else {
        result = static_cast<int64_t>(value);
    }

    TRACE("[{:3}] {}: i64.trunc_sat_f64_s: ({}) -> ({})",
          instance.getActiveContext().getEpilogues().size(),
          getFormattedAddress(instance), value, result);

    stack_pointer[-1] = result;
    return {next_, stack_pointer};
}

Continuation2 F64ConvertI32Signed::action2(Instance& instance,
                                           Value* stack_pointer) const {
    const int32_t value = stack_pointer[-1].i32;
    const double result = static_cast<double>(value);

    TRACE_VERBOSE("[{:3}] {}: f64.convert_i32_s: ({}) -> ({})",
                  instance.getActiveContext().getEpilogues().size(),
                  getFormattedAddress(instance), value, result);

    stack_pointer[-1] = result;
    return {next_, stack_pointer};
}

Continuation2
I32TruncateSaturateF64Signed::action2(Instance& instance,
                                      Value* stack_pointer) const {
    const double value = stack_pointer[-1].f64;

    int32_t result;
    if (std::isnan(value)) {
        result = 0;
    } else if (value <=
               static_cast<double>(std::numeric_limits<int32_t>::min())) {
        result = std::numeric_limits<int32_t>::min();
    } else if (value >=
               static_cast<double>(std::numeric_limits<int32_t>::max()) + 1.0) {
        result = std::numeric_limits<int32_t>::max();
    } else {
        result = static_cast<int32_t>(value);
    }

    TRACE("[{:3}] {}: i32.trunc_sat_f64_s: ({}) -> ({})",
          instance.getActiveContext().getEpilogues().size(),
          getFormattedAddress(instance), value, result);

    stack_pointer[-1] = result;
    return {next_, stack_pointer};
}

Continuation2 F64ConvertI32Unsigned::action2(Instance& instance,
                                             Value* stack_pointer) const {
    const uint32_t value = static_cast<uint32_t>(stack_pointer[-1].i32);
    const double result = static_cast<double>(value);

    TRACE_VERBOSE("[{:3}] {}: f64.convert_i32_u: ({}) -> ({})",
                  instance.getActiveContext().getEpilogues().size(),
                  getFormattedAddress(instance), value, result);

    stack_pointer[-1] = result;
    return {next_, stack_pointer};
}

Continuation I32EqualZero::action(Instance& instance) {
    Context& context = instance.getActiveContext();

    int32_t val = context.pop().i32;
    int32_t result = val == 0 ? 1 : 0;
    context.pushI32(result);

    TRACE_VERBOSE("i32.eqz: ({}) -> ({})", val, result);
    return next_;
}

Continuation2 I32EqualZero::action2(Instance& instance,
                                    Value* stack_pointer) const {
    const int32_t value = stack_pointer[-1].i32;
    const int32_t result = (value == 0) ? 1 : 0;

    TRACE("[{:3}] {}: i32.eqz: ({}) -> {}",
          instance.getActiveContext().getEpilogues().size(),
          getFormattedAddress(instance), value, result);

    stack_pointer[-1] = result;
    return {next_, stack_pointer};
}

Continuation I32Equal::action(Instance& instance) {
    Context& context = instance.getActiveContext();

    int32_t right = context.pop().i32;
    int32_t left = context.pop().i32;
    int32_t result = (left == right) ? 1 : 0;
    context.pushI32(result);

    TRACE_VERBOSE("i32.eq: ({}, {}) -> ({})", left, right, result);
    return next_;
}

Continuation2 I32Equal::action2(Instance& instance,
                                Value* stack_pointer) const {
    const int32_t left = stack_pointer[-2].i32;
    const int32_t right = stack_pointer[-1].i32;
    const int32_t result = (left == right) ? 1 : 0;

    TRACE("[{:3}] {}: i32.eq: ({}, {}) -> {}",
          instance.getActiveContext().getEpilogues().size(),
          getFormattedAddress(instance), left, right, result);

    stack_pointer[-2] = result;
    return {next_, stack_pointer - 1};
}

Continuation I32NotEqual::action(Instance& instance) {
    Context& context = instance.getActiveContext();

    int32_t right = context.pop().i32;
    int32_t left = context.pop().i32;
    int32_t result = (left != right) ? 1 : 0;
    context.pushI32(result);

    TRACE_VERBOSE("i32.ne: ({}, {}) -> ({})", left, right, result);
    return next_;
}

Continuation2 I32NotEqual::action2(Instance& instance,
                                   Value* stack_pointer) const {
    const int32_t left = stack_pointer[-2].i32;
    const int32_t right = stack_pointer[-1].i32;
    const int32_t result = (left != right) ? 1 : 0;

    TRACE("[{:3}] {}: i32.ne: ({}, {}) -> {}",
          instance.getActiveContext().getEpilogues().size(),
          getFormattedAddress(instance), left, right, result);

    stack_pointer[-2] = result;
    return {next_, stack_pointer - 1};
}

Continuation I32LessThanSigned::action(Instance& instance) {
    Context& context = instance.getActiveContext();

    int32_t right = context.pop().i32;
    int32_t left = context.pop().i32;
    int32_t result = (left < right) ? 1 : 0;
    context.pushI32(result);

    TRACE_VERBOSE("i32.lt_s: ({}, {}) -> ({})", left, right, result);
    return next_;
}

Continuation2 I32LessThanSigned::action2(Instance& instance,
                                         Value* stack_pointer) const {
    const int32_t left = stack_pointer[-2].i32;
    const int32_t right = stack_pointer[-1].i32;
    const int32_t result = (left < right) ? 1 : 0;

    TRACE("[{:3}] {}: i32.lt_s: ({}, {}) -> {}",
          instance.getActiveContext().getEpilogues().size(),
          getFormattedAddress(instance), left, right, result);

    stack_pointer[-2] = result;
    return {next_, stack_pointer - 1};
}

Continuation I32LessThanUnsigned::action(Instance& instance) {
    Context& context = instance.getActiveContext();

    uint32_t right = static_cast<uint32_t>(context.pop().i32);
    uint32_t left = static_cast<uint32_t>(context.pop().i32);
    int32_t result = (left < right) ? 1 : 0;
    context.pushI32(result);

    TRACE_VERBOSE("i32.lt_u: ({}, {}) -> ({})", left, right, result);
    return next_;
}

Continuation2 I32LessThanUnsigned::action2(Instance& instance,
                                           Value* stack_pointer) const {
    const uint32_t left = static_cast<uint32_t>(stack_pointer[-2].i32);
    const uint32_t right = static_cast<uint32_t>(stack_pointer[-1].i32);
    const int32_t result = (left < right) ? 1 : 0;

    TRACE("[{:3}] {}: i32.lt_u: ({}, {}) -> {}",
          instance.getActiveContext().getEpilogues().size(),
          getFormattedAddress(instance), left, right, result);

    stack_pointer[-2] = result;
    return {next_, stack_pointer - 1};
}

Continuation I32GreaterThanSigned::action(Instance& instance) {
    Context& context = instance.getActiveContext();

    int32_t right = context.pop().i32;
    int32_t left = context.pop().i32;
    int32_t result = (left > right) ? 1 : 0;
    context.pushI32(result);

    TRACE_VERBOSE("i32.gt_s: ({}, {}) -> ({})", left, right, result);
    return next_;
}

Continuation2 I32GreaterThanSigned::action2(Instance& instance,
                                            Value* stack_pointer) const {
    const int32_t left = stack_pointer[-2].i32;
    const int32_t right = stack_pointer[-1].i32;
    const int32_t result = (left > right) ? 1 : 0;

    TRACE("[{:3}] {}: i32.gt_s: ({}, {}) -> {}",
          instance.getActiveContext().getEpilogues().size(),
          getFormattedAddress(instance), left, right, result);

    stack_pointer[-2] = result;
    return {next_, stack_pointer - 1};
}

Continuation I32GreaterThanUnsigned::action(Instance& instance) {
    Context& context = instance.getActiveContext();

    uint32_t right = static_cast<uint32_t>(context.pop().i32);
    uint32_t left = static_cast<uint32_t>(context.pop().i32);
    int32_t result = (left > right) ? 1 : 0;
    context.pushI32(result);

    TRACE_VERBOSE("i32.gt_u: ({}, {}) -> ({})", left, right, result);
    return next_;
}

Continuation2 I32GreaterThanUnsigned::action2(Instance& instance,
                                              Value* stack_pointer) const {
    const uint32_t left = static_cast<uint32_t>(stack_pointer[-2].i32);
    const uint32_t right = static_cast<uint32_t>(stack_pointer[-1].i32);
    const int32_t result = (left > right) ? 1 : 0;

    TRACE("[{:3}] {}: i32.gt_u: ({}, {}) -> {}",
          instance.getActiveContext().getEpilogues().size(),
          getFormattedAddress(instance), left, right, result);

    stack_pointer[-2] = result;
    return {next_, stack_pointer - 1};
}

Continuation I32LessEqualSigned::action(Instance& instance) {
    Context& context = instance.getActiveContext();

    int32_t right = context.pop().i32;
    int32_t left = context.pop().i32;
    int32_t result = (left <= right) ? 1 : 0;
    context.pushI32(result);

    TRACE_VERBOSE("i32.ge_s: ({}, {}) -> ({})", left, right, result);
    return next_;
}

Continuation2 I32LessEqualSigned::action2(Instance& instance,
                                          Value* stack_pointer) const {
    const int32_t left = stack_pointer[-2].i32;
    const int32_t right = stack_pointer[-1].i32;
    const int32_t result = (left <= right) ? 1 : 0;

    TRACE("[{:3}] {}: i32.le_s: ({}, {}) -> {}",
          instance.getActiveContext().getEpilogues().size(),
          getFormattedAddress(instance), left, right, result);

    stack_pointer[-2] = result;
    return {next_, stack_pointer - 1};
}

Continuation I32LessEqualUnsigned::action(Instance& instance) {
    Context& context = instance.getActiveContext();

    uint32_t right = static_cast<uint32_t>(context.pop().i32);
    uint32_t left = static_cast<uint32_t>(context.pop().i32);
    int32_t result = (left <= right) ? 1 : 0;
    context.pushI32(result);

    TRACE_VERBOSE("i32.ge_u: ({}, {}) -> ({})", left, right, result);
    return next_;
}

Continuation2 I32LessEqualUnsigned::action2(Instance& instance,
                                            Value* stack_pointer) const {
    const uint32_t left = static_cast<uint32_t>(stack_pointer[-2].i32);
    const uint32_t right = static_cast<uint32_t>(stack_pointer[-1].i32);
    const int32_t result = (left <= right) ? 1 : 0;

    TRACE("[{:3}] {}: i32.le_u: ({}, {}) -> {}",
          instance.getActiveContext().getEpilogues().size(),
          getFormattedAddress(instance), left, right, result);

    stack_pointer[-2] = result;
    return {next_, stack_pointer - 1};
}

Continuation I32GreaterEqualSigned::action(Instance& instance) {
    Context& context = instance.getActiveContext();

    int32_t right = context.pop().i32;
    int32_t left = context.pop().i32;
    int32_t result = (left >= right) ? 1 : 0;
    context.pushI32(result);

    TRACE_VERBOSE("i32.ge_s: ({}, {}) -> ({})", left, right, result);
    return next_;
}

Continuation2 I32GreaterEqualSigned::action2(Instance& instance,
                                             Value* stack_pointer) const {
    const int32_t left = stack_pointer[-2].i32;
    const int32_t right = stack_pointer[-1].i32;
    const int32_t result = (left >= right) ? 1 : 0;

    TRACE("[{:3}] {}: i32.ge_s: ({}, {}) -> {}",
          instance.getActiveContext().getEpilogues().size(),
          getFormattedAddress(instance), left, right, result);

    stack_pointer[-2] = result;
    return {next_, stack_pointer - 1};
}

Continuation I32GreaterEqualUnsigned::action(Instance& instance) {
    Context& context = instance.getActiveContext();

    uint32_t right = static_cast<uint32_t>(context.pop().i32);
    uint32_t left = static_cast<uint32_t>(context.pop().i32);
    int32_t result = (left >= right) ? 1 : 0;
    context.pushI32(result);

    TRACE_VERBOSE("i32.ge_u: ({}, {}) -> ({})", left, right, result);
    return next_;
}

Continuation2 I32GreaterEqualUnsigned::action2(Instance& instance,
                                               Value* stack_pointer) const {
    const uint32_t left = static_cast<uint32_t>(stack_pointer[-2].i32);
    const uint32_t right = static_cast<uint32_t>(stack_pointer[-1].i32);
    const int32_t result = (left >= right) ? 1 : 0;

    TRACE("[{:3}] {}: i32.ge_u: ({}, {}) -> {}",
          instance.getActiveContext().getEpilogues().size(),
          getFormattedAddress(instance), left, right, result);

    stack_pointer[-2] = result;
    return {next_, stack_pointer - 1};
}

Continuation I64EqualZero::action(Instance& instance) {
    Context& context = instance.getActiveContext();

    int64_t val = context.pop().i64;
    int32_t result = val == 0 ? 1 : 0;
    context.pushI32(result);

    TRACE_VERBOSE("i64.eqz: ({}) -> ({})", val, result);
    return next_;
}

Continuation2 I64EqualZero::action2(Instance& instance,
                                    Value* stack_pointer) const {
    const int64_t value = stack_pointer[-1].i64;
    const int32_t result = (value == 0) ? 1 : 0;

    TRACE("[{:3}] {}: i64.eqz: ({}) -> {}",
          instance.getActiveContext().getEpilogues().size(),
          getFormattedAddress(instance), value, result);

    stack_pointer[-1] = result;
    return {next_, stack_pointer};
}

Continuation I64Equal::action(Instance& instance) {
    Context& context = instance.getActiveContext();

    int64_t right = context.pop().i64;
    int64_t left = context.pop().i64;
    int32_t result = (left == right) ? 1 : 0;
    context.pushI32(result);

    TRACE_VERBOSE("i64.eq: ({}, {}) -> ({})", left, right, result);
    return next_;
}

Continuation2 I64Equal::action2(Instance& instance,
                                Value* stack_pointer) const {
    const int64_t left = stack_pointer[-2].i64;
    const int64_t right = stack_pointer[-1].i64;
    const int32_t result = (left == right) ? 1 : 0;

    TRACE("[{:3}] {}: i64.eq: ({}, {}) -> {}",
          instance.getActiveContext().getEpilogues().size(),
          getFormattedAddress(instance), left, right, result);

    stack_pointer[-2] = result;
    return {next_, stack_pointer - 1};
}

Continuation I64NotEqual::action(Instance& instance) {
    Context& context = instance.getActiveContext();

    int64_t right = context.pop().i64;
    int64_t left = context.pop().i64;
    int32_t result = (left != right) ? 1 : 0;
    context.pushI32(result);

    TRACE_VERBOSE("i64.ne: ({}, {}) -> ({})", left, right, result);
    return next_;
}

Continuation2 I64NotEqual::action2(Instance& instance,
                                   Value* stack_pointer) const {
    const int64_t left = stack_pointer[-2].i64;
    const int64_t right = stack_pointer[-1].i64;
    const int32_t result = (left != right) ? 1 : 0;

    TRACE("[{:3}] {}: i64.ne: ({}, {}) -> {}",
          instance.getActiveContext().getEpilogues().size(),
          getFormattedAddress(instance), left, right, result);

    stack_pointer[-2] = result;
    return {next_, stack_pointer - 1};
}

Continuation I64LessThanSigned::action(Instance& instance) {
    Context& context = instance.getActiveContext();

    int64_t right = context.pop().i64;
    int64_t left = context.pop().i64;
    int32_t result = (left < right) ? 1 : 0;
    context.pushI32(result);

    TRACE_VERBOSE("i64.lt_s: ({}, {}) -> ({})", left, right, result);
    return next_;
}

Continuation2 I64LessThanSigned::action2(Instance& instance,
                                         Value* stack_pointer) const {
    const int64_t left = stack_pointer[-2].i64;
    const int64_t right = stack_pointer[-1].i64;
    const int32_t result = (left < right) ? 1 : 0;

    TRACE("[{:3}] {}: i64.lt_s: ({}, {}) -> {}",
          instance.getActiveContext().getEpilogues().size(),
          getFormattedAddress(instance), left, right, result);

    stack_pointer[-2] = result;
    return {next_, stack_pointer - 1};
}

Continuation I64LessThanUnsigned::action(Instance& instance) {
    Context& context = instance.getActiveContext();

    uint64_t right = static_cast<uint64_t>(context.pop().i64);
    uint64_t left = static_cast<uint64_t>(context.pop().i64);
    int32_t result = (left < right) ? 1 : 0;
    context.pushI32(result);

    TRACE_VERBOSE("i64.lt_u: ({}, {}) -> ({})", left, right, result);
    return next_;
}

Continuation2 I64LessThanUnsigned::action2(Instance& instance,
                                           Value* stack_pointer) const {
    const uint64_t left = static_cast<uint64_t>(stack_pointer[-2].i64);
    const uint64_t right = static_cast<uint64_t>(stack_pointer[-1].i64);
    const int32_t result = (left < right) ? 1 : 0;

    TRACE("[{:3}] {}: i64.lt_u: ({}, {}) -> {}",
          instance.getActiveContext().getEpilogues().size(),
          getFormattedAddress(instance), left, right, result);

    stack_pointer[-2] = result;
    return {next_, stack_pointer - 1};
}

Continuation I64GreaterThanSigned::action(Instance& instance) {
    Context& context = instance.getActiveContext();

    int64_t right = context.pop().i64;
    int64_t left = context.pop().i64;
    int32_t result = (left > right) ? 1 : 0;
    context.pushI32(result);

    TRACE_VERBOSE("i64.gt_s: ({}, {}) -> ({})", left, right, result);
    return next_;
}

Continuation I64GreaterThanUnsigned::action(Instance& instance) {
    Context& context = instance.getActiveContext();

    uint64_t right = static_cast<uint64_t>(context.pop().i64);
    uint64_t left = static_cast<uint64_t>(context.pop().i64);
    int32_t result = (left > right) ? 1 : 0;
    context.pushI32(result);

    TRACE_VERBOSE("i64.gt_u: ({}, {}) -> ({})", left, right, result);
    return next_;
}

Continuation2 I64GreaterThanUnsigned::action2(Instance& instance,
                                              Value* stack_pointer) const {
    const uint64_t left = static_cast<uint64_t>(stack_pointer[-2].i64);
    const uint64_t right = static_cast<uint64_t>(stack_pointer[-1].i64);
    const int32_t result = (left > right) ? 1 : 0;

    TRACE("[{:3}] {}: i64.gt_u: ({}, {}) -> {}",
          instance.getActiveContext().getEpilogues().size(),
          getFormattedAddress(instance), left, right, result);

    stack_pointer[-2] = result;
    return {next_, stack_pointer - 1};
}

Continuation2 I64GreaterThanSigned::action2(Instance& instance,
                                            Value* stack_pointer) const {
    const int64_t left = stack_pointer[-2].i64;
    const int64_t right = stack_pointer[-1].i64;
    const int32_t result = (left > right) ? 1 : 0;

    TRACE("[{:3}] {}: i64.gt_s: ({}, {}) -> {}",
          instance.getActiveContext().getEpilogues().size(),
          getFormattedAddress(instance), left, right, result);

    stack_pointer[-2] = result;
    return {next_, stack_pointer - 1};
}

Continuation I64LessEqualSigned::action(Instance& instance) {
    Context& context = instance.getActiveContext();

    int64_t right = context.pop().i64;
    int64_t left = context.pop().i64;
    int32_t result = (left <= right) ? 1 : 0;
    context.pushI32(result);

    TRACE_VERBOSE("i64.le_s: ({}, {}) -> ({})", left, right, result);
    return next_;
}

Continuation2 I64LessEqualSigned::action2(Instance& instance,
                                          Value* stack_pointer) const {
    const int64_t left = stack_pointer[-2].i64;
    const int64_t right = stack_pointer[-1].i64;
    const int32_t result = (left <= right) ? 1 : 0;

    TRACE("[{:3}] {}: i64.le_s: ({}, {}) -> {}",
          instance.getActiveContext().getEpilogues().size(),
          getFormattedAddress(instance), left, right, result);

    stack_pointer[-2] = result;
    return {next_, stack_pointer - 1};
}

Continuation I64LessEqualUnsigned::action(Instance& instance) {
    Context& context = instance.getActiveContext();

    uint64_t right = static_cast<uint64_t>(context.pop().i64);
    uint64_t left = static_cast<uint64_t>(context.pop().i64);
    int32_t result = (left <= right) ? 1 : 0;
    context.pushI32(result);

    TRACE_VERBOSE("i64.le_u: ({}, {}) -> ({})", left, right, result);
    return next_;
}

Continuation2 I64LessEqualUnsigned::action2(Instance& instance,
                                            Value* stack_pointer) const {
    const uint64_t left = static_cast<uint64_t>(stack_pointer[-2].i64);
    const uint64_t right = static_cast<uint64_t>(stack_pointer[-1].i64);
    const int32_t result = (left <= right) ? 1 : 0;

    TRACE("[{:3}] {}: i64.le_u: ({}, {}) -> {}",
          instance.getActiveContext().getEpilogues().size(),
          getFormattedAddress(instance), left, right, result);

    stack_pointer[-2] = result;
    return {next_, stack_pointer - 1};
}

Continuation I64GreaterEqualSigned::action(Instance& instance) {
    Context& context = instance.getActiveContext();

    int64_t right = context.pop().i64;
    int64_t left = context.pop().i64;
    int32_t result = (left >= right) ? 1 : 0;
    context.pushI32(result);

    TRACE_VERBOSE("i64.ge_s: ({}, {}) -> ({})", left, right, result);
    return next_;
}

Continuation2 I64GreaterEqualSigned::action2(Instance& instance,
                                             Value* stack_pointer) const {
    const int64_t left = stack_pointer[-2].i64;
    const int64_t right = stack_pointer[-1].i64;
    const int32_t result = (left >= right) ? 1 : 0;

    TRACE("[{:3}] {}: i64.ge_s: ({}, {}) -> {}",
          instance.getActiveContext().getEpilogues().size(),
          getFormattedAddress(instance), left, right, result);

    stack_pointer[-2] = result;
    return {next_, stack_pointer - 1};
}

Continuation I64GreaterEqualUnsigned::action(Instance& instance) {
    Context& context = instance.getActiveContext();

    uint64_t right = static_cast<uint64_t>(context.pop().i64);
    uint64_t left = static_cast<uint64_t>(context.pop().i64);
    int32_t result = (left >= right) ? 1 : 0;
    context.pushI32(result);

    TRACE_VERBOSE("i64.ge_u: ({}, {}) -> ({})", left, right, result);
    return next_;
}

Continuation2 I64GreaterEqualUnsigned::action2(Instance& instance,
                                               Value* stack_pointer) const {
    const uint64_t left = static_cast<uint64_t>(stack_pointer[-2].i64);
    const uint64_t right = static_cast<uint64_t>(stack_pointer[-1].i64);
    const int32_t result = (left >= right) ? 1 : 0;

    TRACE("[{:3}] {}: i64.ge_u: ({}, {}) -> {}",
          instance.getActiveContext().getEpilogues().size(),
          getFormattedAddress(instance), left, right, result);

    stack_pointer[-2] = result;
    return {next_, stack_pointer - 1};
}

Continuation F32Equal::action(Instance& instance) {
    Context& context = instance.getActiveContext();

    float right = context.pop().f32;
    float left = context.pop().f32;
    int32_t result = (left == right) ? 1 : 0;
    context.pushI32(result);

    TRACE_VERBOSE("f32.eq: ({}, {}) -> ({})", left, right, result);
    return next_;
}

Continuation F32NotEqual::action(Instance& instance) {
    Context& context = instance.getActiveContext();

    float right = context.pop().f32;
    float left = context.pop().f32;
    int32_t result = (left != right) ? 1 : 0;
    context.pushI32(result);

    TRACE_VERBOSE("f32.ne: ({}, {}) -> ({})", left, right, result);
    return next_;
}

Continuation F32LessThan::action(Instance& instance) {
    Context& context = instance.getActiveContext();

    float right = context.pop().f32;
    float left = context.pop().f32;
    int32_t result = (left < right) ? 1 : 0;
    context.pushI32(result);

    TRACE_VERBOSE("f32.lt: ({}, {}) -> ({})", left, right, result);
    return next_;
}

Continuation F32GreaterThan::action(Instance& instance) {
    Context& context = instance.getActiveContext();

    float right = context.pop().f32;
    float left = context.pop().f32;
    int32_t result = (left > right) ? 1 : 0;
    context.pushI32(result);

    TRACE_VERBOSE("f32.gt: ({}, {}) -> ({})", left, right, result);
    return next_;
}

Continuation F32LessEqual::action(Instance& instance) {
    Context& context = instance.getActiveContext();

    float right = context.pop().f32;
    float left = context.pop().f32;
    int32_t result = (left <= right) ? 1 : 0;
    context.pushI32(result);

    TRACE_VERBOSE("f32.le: ({}, {}) -> ({})", left, right, result);
    return next_;
}

Continuation F32GreaterEqual::action(Instance& instance) {
    Context& context = instance.getActiveContext();

    float right = context.pop().f32;
    float left = context.pop().f32;
    int32_t result = (left >= right) ? 1 : 0;
    context.pushI32(result);

    TRACE_VERBOSE("f32.ge: ({}, {}) -> ({})", left, right, result);
    return next_;
}

Continuation F64Equal::action(Instance& instance) {
    Context& context = instance.getActiveContext();

    double right = context.pop().f64;
    double left = context.pop().f64;
    int32_t result = (left == right) ? 1 : 0;
    context.pushI32(result);

    TRACE_VERBOSE("f64.eq: ({}, {}) -> ({})", left, right, result);
    return next_;
}

Continuation F64NotEqual::action(Instance& instance) {
    Context& context = instance.getActiveContext();

    double right = context.pop().f64;
    double left = context.pop().f64;
    int32_t result = (left != right) ? 1 : 0;
    context.pushI32(result);

    TRACE_VERBOSE("f64.ne: ({}, {}) -> ({})", left, right, result);
    return next_;
}

Continuation F64LessThan::action(Instance& instance) {
    Context& context = instance.getActiveContext();

    double right = context.pop().f64;
    double left = context.pop().f64;
    int32_t result = (left < right) ? 1 : 0;
    context.pushI32(result);

    TRACE_VERBOSE("f64.lt: ({}, {}) -> ({})", left, right, result);
    return next_;
}

Continuation F64GreaterThan::action(Instance& instance) {
    Context& context = instance.getActiveContext();

    double right = context.pop().f64;
    double left = context.pop().f64;
    int32_t result = (left > right) ? 1 : 0;
    context.pushI32(result);

    TRACE_VERBOSE("f64.gt: ({}, {}) -> ({})", left, right, result);
    return next_;
}

Continuation F64LessEqual::action(Instance& instance) {
    Context& context = instance.getActiveContext();

    double right = context.pop().f64;
    double left = context.pop().f64;
    int32_t result = (left <= right) ? 1 : 0;
    context.pushI32(result);

    TRACE_VERBOSE("f64.le: ({}, {}) -> ({})", left, right, result);
    return next_;
}

Continuation F64GreaterEqual::action(Instance& instance) {
    Context& context = instance.getActiveContext();

    double right = context.pop().f64;
    double left = context.pop().f64;
    int32_t result = (left >= right) ? 1 : 0;
    context.pushI32(result);

    TRACE_VERBOSE("f64.ge: ({}, {}) -> ({})", left, right, result);
    return next_;
}

Continuation I32CountLeadingZeros::action(Instance& instance) {
    Context& context = instance.getActiveContext();

    uint32_t val = static_cast<uint32_t>(context.pop().i32);
    int32_t result = std::countl_zero(val);
    context.pushI32(result);

    TRACE_VERBOSE("i32.clz: ({}) -> ({})", val, result);
    return next_;
}

Continuation2 I32CountLeadingZeros::action2(Instance& instance,
                                            Value* stack_pointer) const {
    const uint32_t value = static_cast<uint32_t>(stack_pointer[-1].i32);
    const int32_t result = std::countl_zero(value);

    TRACE("[{:3}] {}: i32.clz: ({}) -> {}",
          instance.getActiveContext().getEpilogues().size(),
          getFormattedAddress(instance), value, result);

    stack_pointer[-1] = result;
    return {next_, stack_pointer};
}

Continuation I32CountTrailingZeros::action(Instance& instance) {
    Context& context = instance.getActiveContext();

    uint32_t val = static_cast<uint32_t>(context.pop().i32);
    int32_t result = std::countr_zero(val);
    context.pushI32(result);

    TRACE_VERBOSE("i32.ctz: ({}) -> ({})", val, result);
    return next_;
}

Continuation2 I32CountTrailingZeros::action2(Instance& instance,
                                             Value* stack_pointer) const {
    const uint32_t value = static_cast<uint32_t>(stack_pointer[-1].i32);
    const int32_t result = std::countr_zero(value);

    TRACE("[{:3}] {}: i32.ctz: ({}) -> {}",
          instance.getActiveContext().getEpilogues().size(),
          getFormattedAddress(instance), value, result);

    stack_pointer[-1] = result;
    return {next_, stack_pointer};
}

Continuation I32PopCount::action(Instance& instance) {
    Context& context = instance.getActiveContext();

    uint32_t val = static_cast<uint32_t>(context.pop().i32);
    int32_t result = std::popcount(val);
    context.pushI32(result);

    TRACE_VERBOSE("i32.popcnt: ({}) -> ({})", val, result);
    return next_;
}

Continuation2 I32PopCount::action2(Instance& instance,
                                   Value* stack_pointer) const {
    const uint32_t value = static_cast<uint32_t>(stack_pointer[-1].i32);
    const int32_t result = std::popcount(value);

    TRACE("[{:3}] {}: i32.popcnt: ({}) -> {}",
          instance.getActiveContext().getEpilogues().size(),
          getFormattedAddress(instance), value, result);

    stack_pointer[-1] = result;
    return {next_, stack_pointer};
}

Continuation2 I32Add::action2(Instance& instance, Value* stack_pointer) const {
    TRACE("[{:3}] {}: i32.add: ({}, {}) -> {}",
          instance.getActiveContext().getEpilogues().size(),
          getFormattedAddress(instance), stack_pointer[-2].i32,
          stack_pointer[-1].i32, stack_pointer[-2].i32 + stack_pointer[-1].i32);

    stack_pointer[-2] = stack_pointer[-2].i32 + stack_pointer[-1].i32;
    return {next_, stack_pointer - 1};
}

Continuation I32Mul::action(Instance& instance) {
    Context& context = instance.getActiveContext();

    int32_t right = context.pop().i32;
    int32_t left = context.pop().i32;
    int32_t result = left * right;
    context.pushI32(result);

    TRACE_VERBOSE("i32.mul: ({}, {}) -> ({})", left, right, result);
    return next_;
}

Continuation2 I32Mul::action2(Instance& instance, Value* stack_pointer) const {
    const uint32_t left = static_cast<uint32_t>(stack_pointer[-2].i32);
    const uint32_t right = static_cast<uint32_t>(stack_pointer[-1].i32);
    const int32_t result = static_cast<int32_t>(left * right);

    TRACE("[{:3}] {}: i32.mul: ({}, {}) -> {}",
          instance.getActiveContext().getEpilogues().size(),
          getFormattedAddress(instance), stack_pointer[-2].i32,
          stack_pointer[-1].i32, result);

    stack_pointer[-2] = result;
    return {next_, stack_pointer - 1};
}

Continuation2 I32Sub::action2(Instance& instance, Value* stack_pointer) const {
    const uint32_t left = static_cast<uint32_t>(stack_pointer[-2].i32);
    const uint32_t right = static_cast<uint32_t>(stack_pointer[-1].i32);
    const int32_t result = static_cast<int32_t>(left - right);

    TRACE("[{:3}] {}: i32.sub: ({}, {}) -> {}",
          instance.getActiveContext().getEpilogues().size(),
          getFormattedAddress(instance), stack_pointer[-2].i32,
          stack_pointer[-1].i32, result);

    stack_pointer[-2] = result;
    return {next_, stack_pointer - 1};
}

Continuation I32DivideSigned::action(Instance& instance) {
    Context& context = instance.getActiveContext();

    int32_t right = context.pop().i32;
    if (right == 0)
        return trap(instance, "i32.div_s: division by zero", addr_);

    int32_t left = context.pop().i32;
    if (left == std::numeric_limits<int32_t>::min() && right == -1)
        return trap(instance, "i32.div_s: integer overflow (INT32_MIN / -1)",
                    addr_);

    int32_t result = left / right;
    context.pushI32(result);

    TRACE_VERBOSE("i32.div_s: (left={}, right={}) -> ({})", left, right,
                  result);
    return next_;
}

Continuation2 I32DivideSigned::action2(Instance& instance,
                                       Value* stack_pointer) const {
    const int32_t left = stack_pointer[-2].i32;
    const int32_t right = stack_pointer[-1].i32;

    if (right == 0)
        return {trap(instance, "i32.div_s: division by zero", addr_),
                stack_pointer};

    if (left == std::numeric_limits<int32_t>::min() && right == -1)
        return {trap(instance, "i32.div_s: integer overflow (INT32_MIN / -1)",
                     addr_),
                stack_pointer};

    const int32_t result = left / right;

    TRACE("[{:3}] {}: i32.div_s: ({}, {}) -> {}",
          instance.getActiveContext().getEpilogues().size(),
          getFormattedAddress(instance), left, right, result);

    stack_pointer[-2] = result;
    return {next_, stack_pointer - 1};
}

Continuation I32DivideUnsigned::action(Instance& instance) {
    Context& context = instance.getActiveContext();

    uint32_t right = static_cast<uint32_t>(context.pop().i32);
    if (right == 0)
        return trap(instance, "i32.div_u: division by zero", addr_);

    uint32_t left = static_cast<uint32_t>(context.pop().i32);
    uint32_t result = left / right;
    context.pushI32(static_cast<int32_t>(result));

    TRACE_VERBOSE("i32.div_u: (left={}, right={}) -> ({})", left, right,
                  result);
    return next_;
}

Continuation2 I32DivideUnsigned::action2(Instance& instance,
                                         Value* stack_pointer) const {
    const uint32_t left = static_cast<uint32_t>(stack_pointer[-2].i32);
    const uint32_t right = static_cast<uint32_t>(stack_pointer[-1].i32);

    if (right == 0)
        return {trap(instance, "i32.div_u: division by zero", addr_),
                stack_pointer};

    const int32_t result = static_cast<int32_t>(left / right);

    TRACE("[{:3}] {}: i32.div_u: ({}, {}) -> {}",
          instance.getActiveContext().getEpilogues().size(),
          getFormattedAddress(instance), left, right, result);

    stack_pointer[-2] = result;
    return {next_, stack_pointer - 1};
}

Continuation I32RemainderSigned::action(Instance& instance) {
    Context& context = instance.getActiveContext();

    int32_t right = context.pop().i32;
    if (right == 0)
        return trap(instance, "i32.div_s: division by zero", addr_);

    int32_t left = context.pop().i32;
    int32_t result = left % right;
    context.pushI32(result);

    TRACE_VERBOSE("i32.rem_s: ({}, {}) -> ({})", left, right, result);
    return next_;
}

Continuation2 I32RemainderSigned::action2(Instance& instance,
                                          Value* stack_pointer) const {
    const int32_t left = stack_pointer[-2].i32;
    const int32_t right = stack_pointer[-1].i32;

    if (right == 0)
        return {trap(instance, "i32.rem_s: division by zero", addr_),
                stack_pointer};

    int32_t result;
    if (left == std::numeric_limits<int32_t>::min() && right == -1)
        result = 0;
    else
        result = left % right;

    TRACE("[{:3}] {}: i32.rem_s: ({}, {}) -> {}",
          instance.getActiveContext().getEpilogues().size(),
          getFormattedAddress(instance), left, right, result);

    stack_pointer[-2] = result;
    return {next_, stack_pointer - 1};
}

Continuation I32RemainderUnsigned::action(Instance& instance) {
    Context& context = instance.getActiveContext();

    uint32_t right = static_cast<uint32_t>(context.pop().i32);
    if (right == 0)
        return trap(instance, "i32.div_u: division by zero", addr_);

    uint32_t left = static_cast<uint32_t>(context.pop().i32);
    uint32_t result = left % right;
    context.pushI32(static_cast<int32_t>(result));

    TRACE_VERBOSE("i32.rem_u: (left={}, right={}) -> ({})", left, right,
                  result);
    return next_;
}

Continuation2 I32RemainderUnsigned::action2(Instance& instance,
                                            Value* stack_pointer) const {
    const uint32_t left = static_cast<uint32_t>(stack_pointer[-2].i32);
    const uint32_t right = static_cast<uint32_t>(stack_pointer[-1].i32);

    if (right == 0)
        return {trap(instance, "i32.rem_u: division by zero", addr_),
                stack_pointer};

    const int32_t result = static_cast<int32_t>(left % right);

    TRACE("[{:3}] {}: i32.rem_u: ({}, {}) -> {}",
          instance.getActiveContext().getEpilogues().size(),
          getFormattedAddress(instance), left, right, result);

    stack_pointer[-2] = result;
    return {next_, stack_pointer - 1};
}

Continuation I32And::action(Instance& instance) {
    Context& context = instance.getActiveContext();

    int32_t right = context.pop().i32;
    int32_t left = context.pop().i32;
    int32_t result = left & right;
    context.pushI32(result);

    TRACE_VERBOSE("i32.and: ({}, {}) -> ({})", left, right, result);
    return next_;
}

Continuation2 I32And::action2(Instance& instance, Value* stack_pointer) const {
    const int32_t left = stack_pointer[-2].i32;
    const int32_t right = stack_pointer[-1].i32;
    const int32_t result = left & right;

    TRACE("[{:3}] {}: i32.and: ({}, {}) -> {}",
          instance.getActiveContext().getEpilogues().size(),
          getFormattedAddress(instance), left, right, result);

    stack_pointer[-2] = result;
    return {next_, stack_pointer - 1};
}

Continuation I32Or::action(Instance& instance) {
    Context& context = instance.getActiveContext();

    int32_t right = context.pop().i32;
    int32_t left = context.pop().i32;
    int32_t result = left | right;
    context.pushI32(result);

    TRACE_VERBOSE("i32.or: ({}, {}) -> ({})", left, right, result);
    return next_;
}

Continuation2 I32Or::action2(Instance& instance, Value* stack_pointer) const {
    const int32_t left = stack_pointer[-2].i32;
    const int32_t right = stack_pointer[-1].i32;
    const int32_t result = left | right;

    TRACE("[{:3}] {}: i32.or: ({}, {}) -> {}",
          instance.getActiveContext().getEpilogues().size(),
          getFormattedAddress(instance), left, right, result);

    stack_pointer[-2] = result;
    return {next_, stack_pointer - 1};
}

Continuation I32Xor::action(Instance& instance) {
    Context& context = instance.getActiveContext();

    int32_t right = context.pop().i32;
    int32_t left = context.pop().i32;
    int32_t result = left ^ right;
    context.pushI32(result);

    TRACE_VERBOSE("i32.xor: ({}, {}) -> ({})", left, right, result);
    return next_;
}

Continuation2 I32Xor::action2(Instance& instance, Value* stack_pointer) const {
    const int32_t left = stack_pointer[-2].i32;
    const int32_t right = stack_pointer[-1].i32;
    const int32_t result = left ^ right;

    TRACE("[{:3}] {}: i32.xor: ({}, {}) -> {}",
          instance.getActiveContext().getEpilogues().size(),
          getFormattedAddress(instance), left, right, result);

    stack_pointer[-2] = result;
    return {next_, stack_pointer - 1};
}

Continuation I32ShiftLeft::action(Instance& instance) {
    Context& context = instance.getActiveContext();

    int32_t right = context.pop().i32 & 31;
    int32_t left = context.pop().i32;
    int32_t result = left << right;
    context.pushI32(result);

    TRACE_VERBOSE("i32.shl: ({}, {}) -> ({})", left, right, result);
    return next_;
}

Continuation2 I32ShiftLeft::action2(Instance& instance,
                                    Value* stack_pointer) const {
    const uint32_t left = static_cast<uint32_t>(stack_pointer[-2].i32);
    const uint32_t right = static_cast<uint32_t>(stack_pointer[-1].i32) & 31;
    const int32_t result = static_cast<int32_t>(left << right);

    TRACE("[{:3}] {}: i32.shl: ({}, {}) -> {}",
          instance.getActiveContext().getEpilogues().size(),
          getFormattedAddress(instance), stack_pointer[-2].i32,
          stack_pointer[-1].i32, result);

    stack_pointer[-2] = result;
    return {next_, stack_pointer - 1};
}

Continuation I32ShiftRightSigned::action(Instance& instance) {
    Context& context = instance.getActiveContext();

    int32_t right = context.pop().i32 & 31;
    int32_t left = context.pop().i32;
    int32_t result = left >> right;
    context.pushI32(result);

    TRACE_VERBOSE("i32.shr_s: ({}, {}) -> ({})", left, right, result);
    return next_;
}

Continuation2 I32ShiftRightSigned::action2(Instance& instance,
                                           Value* stack_pointer) const {
    const int32_t left = stack_pointer[-2].i32;
    const int32_t right = stack_pointer[-1].i32 & 31;
    const int32_t result = left >> right;

    TRACE("[{:3}] {}: i32.shr_s: ({}, {}) -> {}",
          instance.getActiveContext().getEpilogues().size(),
          getFormattedAddress(instance), left, right, result);

    stack_pointer[-2] = result;
    return {next_, stack_pointer - 1};
}

Continuation I32ShiftRightUnsigned::action(Instance& instance) {
    Context& context = instance.getActiveContext();

    int32_t right = context.pop().i32 & 31;
    uint32_t left = static_cast<uint32_t>(context.pop().i32);
    uint32_t result = left >> right;
    context.pushI32(static_cast<int32_t>(result));

    TRACE_VERBOSE("i32.shr_u: ({}, {}) -> ({})", left, right, result);
    return next_;
}

Continuation2 I32ShiftRightUnsigned::action2(Instance& instance,
                                             Value* stack_pointer) const {
    const uint32_t left = static_cast<uint32_t>(stack_pointer[-2].i32);
    const uint32_t right = static_cast<uint32_t>(stack_pointer[-1].i32) & 31;
    const int32_t result = static_cast<int32_t>(left >> right);

    TRACE("[{:3}] {}: i32.shr_u: ({}, {}) -> {}",
          instance.getActiveContext().getEpilogues().size(),
          getFormattedAddress(instance), left, right, result);

    stack_pointer[-2] = result;
    return {next_, stack_pointer - 1};
}

Continuation I32RotateLeft::action(Instance& instance) {
    Context& context = instance.getActiveContext();

    uint32_t shift = context.pop().i32 & 31;
    uint32_t value = static_cast<uint32_t>(context.pop().i32);
    uint32_t result = std::rotl(value, static_cast<int>(shift));
    context.pushI32(static_cast<int32_t>(result));

    TRACE_VERBOSE("i32.rotl: ({}, {}) -> ({})", value, shift, result);

    return next_;
}

Continuation2 I32RotateLeft::action2(Instance& instance,
                                     Value* stack_pointer) const {
    const uint32_t value = static_cast<uint32_t>(stack_pointer[-2].i32);
    const uint32_t shift = static_cast<uint32_t>(stack_pointer[-1].i32) & 31;
    const int32_t result =
        static_cast<int32_t>(std::rotl(value, static_cast<int>(shift)));

    TRACE("[{:3}] {}: i32.rotl: ({}, {}) -> {}",
          instance.getActiveContext().getEpilogues().size(),
          getFormattedAddress(instance), value, shift, result);

    stack_pointer[-2] = result;
    return {next_, stack_pointer - 1};
}

Continuation I32RotateRight::action(Instance& instance) {
    Context& context = instance.getActiveContext();

    uint32_t shift = context.pop().i32 & 31;
    uint32_t value = static_cast<uint32_t>(context.pop().i32);
    uint32_t result = std::rotr(value, static_cast<int>(shift));
    context.pushI32(static_cast<int32_t>(result));

    TRACE_VERBOSE("i32.rotl: ({}, {}) -> ({})", value, shift, result);

    return next_;
}

Continuation I64CountLeadingZeros::action(Instance& instance) {
    Context& context = instance.getActiveContext();

    uint64_t val = static_cast<uint64_t>(context.pop().i64);
    int64_t result;

    if (val == 0)
        result = 64;
    else
        result = __builtin_clzll(val);

    context.pushI64(result);

    TRACE_VERBOSE("i64.clz: ({}) -> ({})", val, result);
    return next_;
}

Continuation2 I64CountLeadingZeros::action2(Instance& instance,
                                            Value* stack_pointer) const {
    const uint64_t value = static_cast<uint64_t>(stack_pointer[-1].i64);
    const int64_t result = std::countl_zero(value);

    TRACE("[{:3}] {}: i64.clz: ({}) -> {}",
          instance.getActiveContext().getEpilogues().size(),
          getFormattedAddress(instance), value, result);

    stack_pointer[-1] = result;
    return {next_, stack_pointer};
}

Continuation2 I64PopCount::action2(Instance& instance,
                                   Value* stack_pointer) const {
    const uint64_t value = static_cast<uint64_t>(stack_pointer[-1].i64);
    const int64_t result = std::popcount(value);

    TRACE("[{:3}] {}: i64.popcnt: ({}) -> {}",
          instance.getActiveContext().getEpilogues().size(),
          getFormattedAddress(instance), value, result);

    stack_pointer[-1] = result;
    return {next_, stack_pointer};
}

Continuation I64CountTrailingZeros::action(Instance& instance) {
    Context& context = instance.getActiveContext();

    uint64_t val = static_cast<uint64_t>(context.pop().i64);
    int64_t result;

    if (val == 0)
        result = 64;
    else
        result = __builtin_ctzll(val);

    context.pushI64(result);

    TRACE_VERBOSE("i64.ctz: ({}) -> ({})", val, result);
    return next_;
}

Continuation I64PopCount::action(Instance& instance) {
    Context& context = instance.getActiveContext();

    uint64_t val = static_cast<uint64_t>(context.pop().i64);
    int64_t result = std::popcount(val);
    context.pushI64(result);

    TRACE_VERBOSE("i64.popcnt: ({}) -> ({})", val, result);
    return next_;
}

Continuation I64Add::action(Instance& instance) {
    Context& context = instance.getActiveContext();

    int64_t right = context.pop().i64;
    int64_t left = context.pop().i64;
    int64_t result = left + right;
    context.pushI64(result);

    TRACE_VERBOSE("i64.add: ({}, {}) -> ({})", left, right, result);
    return next_;
}

Continuation2 I64Add::action2(Instance& instance, Value* stack_pointer) const {
    const uint64_t left = static_cast<uint64_t>(stack_pointer[-2].i64);
    const uint64_t right = static_cast<uint64_t>(stack_pointer[-1].i64);
    const int64_t result = static_cast<int64_t>(left + right);

    TRACE("[{:3}] {}: i64.add: ({}, {}) -> {}",
          instance.getActiveContext().getEpilogues().size(),
          getFormattedAddress(instance), left, right, result);

    stack_pointer[-2] = result;
    return {next_, stack_pointer - 1};
}

Continuation I64Sub::action(Instance& instance) {
    Context& context = instance.getActiveContext();

    int64_t right = context.pop().i64;
    int64_t left = context.pop().i64;
    int64_t result = left - right;
    context.pushI64(result);

    TRACE_VERBOSE("i64.sub: ({}, {}) -> ({})", left, right, result);
    return next_;
}

Continuation2 I64Sub::action2(Instance& instance, Value* stack_pointer) const {
    const uint64_t left = static_cast<uint64_t>(stack_pointer[-2].i64);
    const uint64_t right = static_cast<uint64_t>(stack_pointer[-1].i64);
    const int64_t result = static_cast<int64_t>(left - right);

    TRACE("[{:3}] {}: i64.sub: ({}, {}) -> {}",
          instance.getActiveContext().getEpilogues().size(),
          getFormattedAddress(instance), left, right, result);

    stack_pointer[-2] = result;
    return {next_, stack_pointer - 1};
}

Continuation I64Mul::action(Instance& instance) {
    Context& context = instance.getActiveContext();

    int64_t right = context.pop().i64;
    int64_t left = context.pop().i64;
    int64_t result = left * right;
    context.pushI64(result);

    TRACE_VERBOSE("i64.mul: ({}, {}) -> ({})", left, right, result);
    return next_;
}

Continuation2 I64Mul::action2(Instance& instance, Value* stack_pointer) const {
    const uint64_t left = static_cast<uint64_t>(stack_pointer[-2].i64);
    const uint64_t right = static_cast<uint64_t>(stack_pointer[-1].i64);
    const int64_t result = static_cast<int64_t>(left * right);

    TRACE("[{:3}] {}: i64.mul: ({}, {}) -> {}",
          instance.getActiveContext().getEpilogues().size(),
          getFormattedAddress(instance), left, right, result);

    stack_pointer[-2] = result;
    return {next_, stack_pointer - 1};
}

Continuation I64DivideSigned::action(Instance& instance) {
    Context& context = instance.getActiveContext();

    int64_t right = context.pop().i64;
    if (right == 0)
        return trap(instance, "i64.div_s: division by zero", addr_);

    int64_t left = context.pop().i64;
    if (left == std::numeric_limits<int64_t>::min() && right == -1)
        return trap(instance, "i64.div_s: integer overflow (INT64_MIN / -1)",
                    addr_);

    int64_t result = left / right;
    context.pushI64(result);

    TRACE_VERBOSE("i64.div_s: ({}, {}) -> ({})", left, right, result);
    return next_;
}

Continuation2 I64DivideSigned::action2(Instance& instance,
                                       Value* stack_pointer) const {
    const int64_t left = stack_pointer[-2].i64;
    const int64_t right = stack_pointer[-1].i64;

    if (right == 0)
        return {trap(instance, "i64.div_s: division by zero", addr_),
                stack_pointer};

    if (left == std::numeric_limits<int64_t>::min() && right == -1)
        return {trap(instance, "i64.div_s: integer overflow (INT64_MIN / -1)",
                     addr_),
                stack_pointer};

    const int64_t result = left / right;

    TRACE("[{:3}] {}: i64.div_s: ({}, {}) -> {}",
          instance.getActiveContext().getEpilogues().size(),
          getFormattedAddress(instance), left, right, result);

    stack_pointer[-2] = result;
    return {next_, stack_pointer - 1};
}

Continuation2 I64DivideUnsigned::action2(Instance& instance,
                                         Value* stack_pointer) const {
    const uint64_t left = static_cast<uint64_t>(stack_pointer[-2].i64);
    const uint64_t right = static_cast<uint64_t>(stack_pointer[-1].i64);

    if (right == 0)
        return {trap(instance, "i64.div_u: division by zero", addr_),
                stack_pointer};

    const uint64_t result = left / right;

    TRACE("[{:3}] {}: i64.div_u: ({}, {}) -> {}",
          instance.getActiveContext().getEpilogues().size(),
          getFormattedAddress(instance), left, right, result);

    stack_pointer[-2] = static_cast<int64_t>(result);
    return {next_, stack_pointer - 1};
}

Continuation I64DivideUnsigned::action(Instance& instance) {
    Context& context = instance.getActiveContext();

    uint64_t right = static_cast<uint64_t>(context.pop().i64);
    if (right == 0)
        return trap(instance, "i64.div_u: division by zero", addr_);

    uint64_t left = static_cast<uint64_t>(context.pop().i64);
    uint64_t result = left / right;
    context.pushI64(static_cast<int64_t>(result));

    TRACE_VERBOSE("i64.div_u: (left={}, right={}) -> ({})", left, right,
                  result);
    return next_;
}

Continuation I64RemainderSigned::action(Instance& instance) {
    Context& context = instance.getActiveContext();

    int64_t right = context.pop().i64;
    if (right == 0)
        return trap(instance, "i64.rem_s: division by zero", addr_);

    int64_t left = context.pop().i64;
    int64_t result = left % right;
    context.pushI64(result);

    TRACE_VERBOSE("i64.rem_s: ({}, {}) -> ({})", left, right, result);
    return next_;
}

Continuation2 I64RemainderSigned::action2(Instance& instance,
                                          Value* stack_pointer) const {
    const int64_t left = stack_pointer[-2].i64;
    const int64_t right = stack_pointer[-1].i64;

    if (right == 0)
        return {trap(instance, "i64.rem_s: division by zero", addr_),
                stack_pointer};

    int64_t result;
    if (left == std::numeric_limits<int64_t>::min() && right == -1)
        result = 0;
    else
        result = left % right;

    TRACE("[{:3}] {}: i64.rem_s: ({}, {}) -> {}",
          instance.getActiveContext().getEpilogues().size(),
          getFormattedAddress(instance), left, right, result);

    stack_pointer[-2] = result;
    return {next_, stack_pointer - 1};
}

Continuation2 I64RemainderUnsigned::action2(Instance& instance,
                                            Value* stack_pointer) const {
    const uint64_t left = static_cast<uint64_t>(stack_pointer[-2].i64);
    const uint64_t right = static_cast<uint64_t>(stack_pointer[-1].i64);

    if (right == 0)
        return {trap(instance, "i64.rem_u: division by zero", addr_),
                stack_pointer};

    const uint64_t result = left % right;

    TRACE("[{:3}] {}: i64.rem_u: ({}, {}) -> {}",
          instance.getActiveContext().getEpilogues().size(),
          getFormattedAddress(instance), left, right, result);

    stack_pointer[-2] = static_cast<int64_t>(result);
    return {next_, stack_pointer - 1};
}

Continuation I64RemainderUnsigned::action(Instance& instance) {
    Context& context = instance.getActiveContext();

    uint64_t right = static_cast<uint64_t>(context.pop().i64);
    if (right == 0)
        return trap(instance, "i64.rem_u: division by zero", addr_);

    uint64_t left = static_cast<uint64_t>(context.pop().i64);
    uint64_t result = left % right;
    context.pushI64(static_cast<int64_t>(result));

    TRACE_VERBOSE("i64.rem_u: (left={}, right={}) -> ({})", left, right,
                  result);
    return next_;
}

Continuation I64And::action(Instance& instance) {
    Context& context = instance.getActiveContext();

    int64_t right = context.pop().i64;
    int64_t left = context.pop().i64;
    int64_t result = left & right;
    context.pushI64(result);

    TRACE_VERBOSE("i64.and: ({}, {}) -> ({})", left, right, result);
    return next_;
}

Continuation2 I64And::action2(Instance& instance, Value* stack_pointer) const {
    const int64_t left = stack_pointer[-2].i64;
    const int64_t right = stack_pointer[-1].i64;
    const int64_t result = left & right;

    TRACE("[{:3}] {}: i64.and: ({}, {}) -> {}",
          instance.getActiveContext().getEpilogues().size(),
          getFormattedAddress(instance), left, right, result);

    stack_pointer[-2] = result;
    return {next_, stack_pointer - 1};
}

Continuation I64Or::action(Instance& instance) {
    Context& context = instance.getActiveContext();

    int64_t right = context.pop().i64;
    int64_t left = context.pop().i64;
    int64_t result = left | right;
    context.pushI64(result);

    TRACE_VERBOSE("i64.or: ({}, {}) -> ({})", left, right, result);
    return next_;
}

Continuation2 I64Or::action2(Instance& instance, Value* stack_pointer) const {
    const int64_t left = stack_pointer[-2].i64;
    const int64_t right = stack_pointer[-1].i64;
    const int64_t result = left | right;

    TRACE("[{:3}] {}: i64.or: ({}, {}) -> {}",
          instance.getActiveContext().getEpilogues().size(),
          getFormattedAddress(instance), left, right, result);

    stack_pointer[-2] = result;
    return {next_, stack_pointer - 1};
}

Continuation I64Xor::action(Instance& instance) {
    Context& context = instance.getActiveContext();

    int64_t right = context.pop().i64;
    int64_t left = context.pop().i64;
    int64_t result = left ^ right;
    context.pushI64(result);

    TRACE_VERBOSE("i64.xor: ({}, {}) -> ({})", left, right, result);
    return next_;
}

Continuation2 I64Xor::action2(Instance& instance, Value* stack_pointer) const {
    const int64_t left = stack_pointer[-2].i64;
    const int64_t right = stack_pointer[-1].i64;
    const int64_t result = left ^ right;

    TRACE("[{:3}] {}: i64.xor: ({}, {}) -> {}",
          instance.getActiveContext().getEpilogues().size(),
          getFormattedAddress(instance), left, right, result);

    stack_pointer[-2] = result;
    return {next_, stack_pointer - 1};
}

Continuation I64ShiftLeft::action(Instance& instance) {
    Context& context = instance.getActiveContext();

    int64_t right = context.pop().i64 & 63;
    int64_t left = context.pop().i64;
    int64_t result = left << right;
    context.pushI64(result);

    TRACE_VERBOSE("i64.shl: ({}, {}) -> ({})", left, right, result);
    return next_;
}

Continuation2 I64ShiftLeft::action2(Instance& instance,
                                    Value* stack_pointer) const {
    const uint64_t left = static_cast<uint64_t>(stack_pointer[-2].i64);
    const uint64_t right = static_cast<uint64_t>(stack_pointer[-1].i64) & 63;
    const int64_t result = static_cast<int64_t>(left << right);

    TRACE("[{:3}] {}: i64.shl: ({}, {}) -> {}",
          instance.getActiveContext().getEpilogues().size(),
          getFormattedAddress(instance), left, right, result);

    stack_pointer[-2] = result;
    return {next_, stack_pointer - 1};
}

Continuation I64ShiftRightSigned::action(Instance& instance) {
    Context& context = instance.getActiveContext();

    int64_t right = context.pop().i64 & 63;
    int64_t left = context.pop().i64;
    int64_t result = left >> right;
    context.pushI64(result);

    TRACE_VERBOSE("i64.shr_s: ({}, {}) -> ({})", left, right, result);
    return next_;
}

Continuation2 I64ShiftRightSigned::action2(Instance& instance,
                                           Value* stack_pointer) const {
    const int64_t left = stack_pointer[-2].i64;
    const uint64_t right = static_cast<uint64_t>(stack_pointer[-1].i64) & 63;
    const int64_t result = left >> right;

    TRACE("[{:3}] {}: i64.shr_s: ({}, {}) -> {}",
          instance.getActiveContext().getEpilogues().size(),
          getFormattedAddress(instance), left, right, result);

    stack_pointer[-2] = result;
    return {next_, stack_pointer - 1};
}

Continuation I64ShiftRightUnsigned::action(Instance& instance) {
    Context& context = instance.getActiveContext();

    int64_t right = context.pop().i64 & 63;
    uint64_t left = static_cast<uint64_t>(context.pop().i64);
    uint64_t result = left >> right;
    context.pushI64(static_cast<int64_t>(result));

    TRACE_VERBOSE("i64.shr_u: ({}, {}) -> ({})", left, right, result);
    return next_;
}

Continuation2 I64ShiftRightUnsigned::action2(Instance& instance,
                                             Value* stack_pointer) const {
    const uint64_t left = static_cast<uint64_t>(stack_pointer[-2].i64);
    const uint64_t right = static_cast<uint64_t>(stack_pointer[-1].i64) & 63;
    const int64_t result = static_cast<int64_t>(left >> right);

    TRACE("[{:3}] {}: i64.shr_u: ({}, {}) -> {}",
          instance.getActiveContext().getEpilogues().size(),
          getFormattedAddress(instance), left, right, result);

    stack_pointer[-2] = result;
    return {next_, stack_pointer - 1};
}

Continuation I64RotateLeft::action(Instance& instance) {
    Context& context = instance.getActiveContext();

    uint64_t y = static_cast<uint64_t>(context.pop().i64) & 63;
    uint64_t x = static_cast<uint64_t>(context.pop().i64);
    uint64_t result = __builtin_rotateleft64(x, y);
    context.pushI64(static_cast<int64_t>(result));

    TRACE_VERBOSE("i64.rotl: ({}, {}) -> ({})", x, y, result);
    return next_;
}

Continuation2 I64RotateLeft::action2(Instance& instance,
                                     Value* stack_pointer) const {
    const uint64_t value = static_cast<uint64_t>(stack_pointer[-2].i64);
    const uint64_t shift = static_cast<uint64_t>(stack_pointer[-1].i64) & 63;
    const int64_t result =
        static_cast<int64_t>(std::rotl(value, static_cast<int>(shift)));

    TRACE("[{:3}] {}: i64.rotl: ({}, {}) -> {}",
          instance.getActiveContext().getEpilogues().size(),
          getFormattedAddress(instance), value, shift, result);

    stack_pointer[-2] = result;
    return {next_, stack_pointer - 1};
}

Continuation I64RotateRight::action(Instance& instance) {
    Context& context = instance.getActiveContext();

    uint64_t y = static_cast<uint64_t>(context.pop().i64) & 63;
    uint64_t x = static_cast<uint64_t>(context.pop().i64);
    uint64_t result = __builtin_rotateright64(x, y);
    context.pushI64(static_cast<int64_t>(result));

    TRACE_VERBOSE("i64.rotr: ({}, {}) -> ({})", x, y, result);
    return next_;
}

Continuation F32Mul::action(Instance& instance) {
    Context& context = instance.getActiveContext();

    float right = context.pop().f32;
    float left = context.pop().f32;
    float result = left * right;
    context.push(result);

    TRACE_VERBOSE("f32.mul: ({}, {}) -> ({})", left, right, result);
    return next_;
}

Continuation F32Div::action(Instance& instance) {
    Context& context = instance.getActiveContext();

    float right = context.pop().f32;
    float left = context.pop().f32;
    float result = left / right;
    context.push(result);

    TRACE_VERBOSE("f32.div: ({}, {}) -> ({})", left, right, result);
    return next_;
}

Continuation F64Mul::action(Instance& instance) {
    Context& context = instance.getActiveContext();

    double right = context.pop().f64;
    double left = context.pop().f64;
    double result = left * right;
    context.push(result);

    TRACE_VERBOSE("f64.mul: ({}, {}) -> ({})", left, right, result);
    return next_;
}

Continuation F64Div::action(Instance& instance) {
    Context& context = instance.getActiveContext();

    double right = context.pop().f64;
    double left = context.pop().f64;
    double result = left / right;
    context.push(result);

    TRACE_VERBOSE("f64.div: ({}, {}) -> ({})", left, right, result);
    return next_;
}

Continuation F64CopySign::action(Instance& instance) {
    Context& context = instance.getActiveContext();

    double y = context.pop().f64;
    double x = context.pop().f64;
    double result = std::copysign(x, y);
    context.push(result);

    TRACE_VERBOSE("f64.copysign: ({}, {}) -> ({})", x, y, result);
    return next_;
}

Continuation I32WrapI64::action(Instance& instance) {
    Context& context = instance.getActiveContext();

    int64_t val = context.pop().i64;
    int32_t result = static_cast<int32_t>(val);
    context.pushI32(result);

    TRACE_VERBOSE("i32.wrap_i64: ({}) -> ({})", val, result);
    return next_;
}

Continuation2 I32WrapI64::action2(Instance& instance,
                                  Value* stack_pointer) const {
    const int32_t result = static_cast<int32_t>(stack_pointer[-1].i64);

    TRACE("[{:3}] {}: i32.wrap_i64: ({}) -> ({})",
          instance.getActiveContext().getEpilogues().size(),
          getFormattedAddress(instance), stack_pointer[-1].i64, result);

    stack_pointer[-1] = result;
    return {next_, stack_pointer};
}

Continuation I64ExtendI32Signed::action(Instance& instance) {
    Context& context = instance.getActiveContext();

    int32_t val = context.pop().i32;
    context.pushI64(val);

    TRACE_VERBOSE("i64.extend_i32_s: ({}) -> ({})", val, val);
    return next_;
}

Continuation2 I64ExtendI32Signed::action2(Instance& instance,
                                          Value* stack_pointer) const {
    const int64_t result = static_cast<int64_t>(stack_pointer[-1].i32);

    TRACE("[{:3}] {}: i64.extend_i32_s: ({}) -> ({})",
          instance.getActiveContext().getEpilogues().size(),
          getFormattedAddress(instance), stack_pointer[-1].i32, result);

    stack_pointer[-1] = result;
    return {next_, stack_pointer};
}

Continuation I64ExtendI32Unsigned::action(Instance& instance) {
    Context& context = instance.getActiveContext();

    uint32_t val = static_cast<uint32_t>(context.pop().i32);
    context.pushI64(val);

    TRACE_VERBOSE("extend_i32_u: ({}) -> ({})", val, val);
    return next_;
}

Continuation2 I64ExtendI32Unsigned::action2(Instance& instance,
                                            Value* stack_pointer) const {
    const int64_t result =
        static_cast<int64_t>(static_cast<uint32_t>(stack_pointer[-1].i32));

    TRACE("[{:3}] {}: i64.extend_i32_u: ({}) -> ({})",
          instance.getActiveContext().getEpilogues().size(),
          getFormattedAddress(instance), stack_pointer[-1].i32, result);

    stack_pointer[-1] = result;
    return {next_, stack_pointer};
}

Continuation F32ConvertI32Signed::action(Instance& instance) {
    Context& context = instance.getActiveContext();

    int32_t val = context.pop().i32;
    context.push(static_cast<float>(val));

    TRACE_VERBOSE("f32.convert_s_i32: ({}) -> ({})", val,
                  static_cast<float>(val));
    return next_;
}

Continuation F32DemoteF64::action(Instance& instance) {
    Context& context = instance.getActiveContext();

    double val = context.pop().f64;
    context.push(static_cast<float>(val));

    TRACE_VERBOSE("f32.demote_f64: ({}) -> ({})", val, static_cast<float>(val));
    return next_;
}

Continuation F64ConvertI32Signed::action(Instance& instance) {
    Context& context = instance.getActiveContext();

    int32_t val = context.pop().i32;
    context.push(static_cast<double>(val));

    TRACE_VERBOSE("f64.convert_i32_s: ({}) -> ({})", val,
                  static_cast<double>(val));
    return next_;
}

Continuation F64PromoteF32::action(Instance& instance) {
    Context& context = instance.getActiveContext();

    float val = context.pop().f32;
    context.push(static_cast<double>(val));

    TRACE_VERBOSE("f64.promote_f32: ({}) -> ({})", val,
                  static_cast<double>(val));
    return next_;
}

Continuation I32Extend8Signed::action(Instance& instance) {
    Context& context = instance.getActiveContext();

    int32_t val = context.pop().i32;
    int32_t result = static_cast<int8_t>(val);
    context.push(result);

    TRACE_VERBOSE("i32.extend8_s: ({}) -> ({})", val, result);
    return next_;
}

Continuation2 I32Extend8Signed::action2(Instance& instance,
                                        Value* stack_pointer) const {
    const int32_t result = static_cast<int8_t>(stack_pointer[-1].i32);

    TRACE("[{:3}] {}: i32.extend8_s: ({}) -> ({})",
          instance.getActiveContext().getEpilogues().size(),
          getFormattedAddress(instance), stack_pointer[-1].i32, result);

    stack_pointer[-1] = result;
    return {next_, stack_pointer};
}

Continuation I32Extend16Signed::action(Instance& instance) {
    Context& context = instance.getActiveContext();

    int32_t val = context.pop().i32;
    int32_t result = static_cast<int16_t>(val);
    context.push(result);

    TRACE_VERBOSE("i32.extend16_s: ({}) -> ({})", val, result);
    return next_;
}

Continuation2 I32Extend16Signed::action2(Instance& instance,
                                         Value* stack_pointer) const {
    const int32_t result = static_cast<int16_t>(stack_pointer[-1].i32);

    TRACE("[{:3}] {}: i32.extend16_s: ({}) -> ({})",
          instance.getActiveContext().getEpilogues().size(),
          getFormattedAddress(instance), stack_pointer[-1].i32, result);

    stack_pointer[-1] = result;
    return {next_, stack_pointer};
}

Continuation2 I64Extend32Signed::action2(Instance& instance,
                                         Value* stack_pointer) const {
    const int64_t result = static_cast<int32_t>(stack_pointer[-1].i64);

    TRACE("[{:3}] {}: i64.extend32_s: ({}) -> ({})",
          instance.getActiveContext().getEpilogues().size(),
          getFormattedAddress(instance), stack_pointer[-1].i64, result);

    stack_pointer[-1] = result;
    return {next_, stack_pointer};
}

Continuation I64Extend8Signed::action(Instance& instance) {
    Context& context = instance.getActiveContext();

    int64_t val = context.pop().i64;
    int64_t result = static_cast<int8_t>(val);
    context.push(result);

    TRACE_VERBOSE("i64.extend8_s: ({}) -> ({})", val, result);
    return next_;
}

Continuation I64Extend16Signed::action(Instance& instance) {
    Context& context = instance.getActiveContext();

    int64_t val = context.pop().i64;
    int64_t result = static_cast<int16_t>(val);
    context.push(result);

    TRACE_VERBOSE("i64.extend16_s: ({}) -> ({})", val, result);
    return next_;
}

Continuation I64Extend32Signed::action(Instance& instance) {
    Context& context = instance.getActiveContext();

    int64_t val = context.pop().i64;
    int64_t result = static_cast<int32_t>(val);
    context.push(result);

    TRACE_VERBOSE("i64.extend32_s: ({}) -> ({})", val, result);
    return next_;
}

} // namespace runtime::operations
