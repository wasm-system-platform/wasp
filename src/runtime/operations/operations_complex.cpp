#include "runtime/operations/operations_complex.hpp"
#include "runtime/instance.hpp"
#include "runtime/operations/operations.hpp"
#include "runtime/operations/operations_complex_impl.hpp"

namespace runtime::operations {

Continuation LocalAddConstCall::action(Instance& instance) {
    Context& ctxt = instance.getActiveContext();

    Value value = ctxt.getLocal(local_idx_);
    value += immediate_;

    ctxt.push(value);
    ctxt.getEpilogues().push(next_);

    Function& func = instance.getGlobalState().getFunction(func_idx_);
    return func.enterFrame(ctxt);
}

Continuation2 LocalAddConstCall::action2(Instance& instance,
                                         Value* stack_pointer) const {
    const uint32_t value =
        static_cast<uint32_t>(stack_pointer[local_offset_].i32);
    stack_pointer[0] = static_cast<int32_t>(value + immediate_);

    TRACE_VERBOSE(
        "[{:3}] {}: [local.get {}, i32.const {}, i32.add, call {}]: () -> "
        "({})",
        instance.getActiveContext().getEpilogues().size(),
        instance.getGlobalState().getDebugInfo().getFormattedLocation(addr_),
        local_offset_, immediate_, func_idx_, stack_pointer[0].i32);

    instance.getActiveContext().getEpilogues().push(next_);

    Function& func = instance.getGlobalState().getFunction(func_idx_);
    return {func.getEntry(), func.enterFrame2(stack_pointer + 1)};
}

std::ptrdiff_t LocalAddConstCall::getStackEffect(
    const std::vector<FunctionType>& func_types) const {
    return stack_effect_ + 1;
}

Continuation LocalSubConstCall::action(Instance& instance) {
    Context& ctxt = instance.getActiveContext();

    Value value = ctxt.getLocal(local_idx_);
    value -= immediate_;

    ctxt.push(value);
    ctxt.getEpilogues().push(next_);

    Function& func = instance.getGlobalState().getFunction(func_idx_);
    return func.enterFrame(ctxt);
}

Continuation2 LocalSubConstCall::action2(Instance& instance,
                                         Value* stack_pointer) const {
    stack_pointer[0] = stack_pointer[local_offset_] - immediate_;

    TRACE_VERBOSE(
        "[{:3}] {}: [local.get {}, i32.const {}, i32.sub, call {}]: () -> "
        "({})",
        instance.getActiveContext().getEpilogues().size(),
        instance.getGlobalState().getDebugInfo().getFormattedLocation(addr_),
        local_offset_, immediate_, func_idx_, stack_pointer[1].i32);

    instance.getActiveContext().getEpilogues().push(next_);

    Function& func = instance.getGlobalState().getFunction(func_idx_);
    return {func.getEntry(), func.enterFrame2(stack_pointer + 1)};
}

std::ptrdiff_t LocalSubConstCall::getStackEffect(
    const std::vector<FunctionType>& func_types) const {
    return stack_effect_ + 1;
}

Continuation2 I32LocalSubConstSet::action2(Instance& instance,
                                           Value* stack_pointer) const {
    const uint32_t value =
        static_cast<uint32_t>(stack_pointer[source_offset_].i32);
    stack_pointer[target_offset_] = static_cast<int32_t>(value - immediate_);

    TRACE_VERBOSE(
        "[{:3}] {}: [local.get {}, i32.const {}, i32.sub, local.set {}]: "
        "() -> ()",
        instance.getActiveContext().getEpilogues().size(),
        instance.getGlobalState().getDebugInfo().getFormattedLocation(addr_),
        source_offset_, immediate_, target_offset_);

    return {next_, stack_pointer};
}

Continuation2 I32LocalSubConst::action2(Instance& instance,
                                        Value* stack_pointer) const {
    const uint32_t value =
        static_cast<uint32_t>(stack_pointer[local_offset_].i32);
    stack_pointer[local_offset_] = static_cast<int32_t>(value - immediate_);

    TRACE_VERBOSE(
        "[{:3}] {}: [local.get {}, i32.const {}, i32.sub, local.set {}]: "
        "() -> ()",
        instance.getActiveContext().getEpilogues().size(),
        instance.getGlobalState().getDebugInfo().getFormattedLocation(addr_),
        local_offset_, immediate_, local_offset_);

    return {next_, stack_pointer};
}

Continuation2 I32LocalAddConst::action2(Instance& instance,
                                        Value* stack_pointer) const {
    const uint32_t value =
        static_cast<uint32_t>(stack_pointer[local_offset_].i32);
    stack_pointer[local_offset_] = static_cast<int32_t>(value + immediate_);

    TRACE_VERBOSE(
        "[{:3}] {}: [local.get {}, i32.const {}, i32.add, local.set {}]: "
        "() -> ()",
        instance.getActiveContext().getEpilogues().size(),
        instance.getGlobalState().getDebugInfo().getFormattedLocation(addr_),
        local_offset_, immediate_, local_offset_);

    return {next_, stack_pointer};
}

Continuation2 I32LocalAddConstSet::action2(Instance& instance,
                                           Value* stack_pointer) const {
    const uint32_t value =
        static_cast<uint32_t>(stack_pointer[source_offset_].i32);
    stack_pointer[target_offset_] = static_cast<int32_t>(value + immediate_);

    TRACE_VERBOSE(
        "[{:3}] {}: [local.get {}, i32.const {}, i32.add, local.set {}]: "
        "() -> ()",
        instance.getActiveContext().getEpilogues().size(),
        instance.getGlobalState().getDebugInfo().getFormattedLocation(addr_),
        source_offset_, immediate_, target_offset_);

    return {next_, stack_pointer};
}

Continuation2 I32LocalAddConstTeeTo::action2(Instance& instance,
                                             Value* stack_pointer) const {
    const uint32_t value =
        static_cast<uint32_t>(stack_pointer[source_offset_].i32);
    const Value result = static_cast<int32_t>(value + immediate_);
    stack_pointer[target_offset_] = result;
    stack_pointer[0] = result;

    TRACE_VERBOSE(
        "[{:3}] {}: [local.get {}, i32.const {}, i32.add, local.tee {}]: "
        "() -> ({})",
        instance.getActiveContext().getEpilogues().size(),
        instance.getGlobalState().getDebugInfo().getFormattedLocation(addr_),
        source_offset_, immediate_, target_offset_, result.i32);

    return {next_, stack_pointer + 1};
}

Continuation2 I32LocalAddConstTee::action2(Instance& instance,
                                           Value* stack_pointer) const {
    const uint32_t value =
        static_cast<uint32_t>(stack_pointer[local_offset_].i32);
    const Value result = static_cast<int32_t>(value + immediate_);
    stack_pointer[local_offset_] = result;
    stack_pointer[0] = result;

    TRACE_VERBOSE(
        "[{:3}] {}: [local.get {}, i32.const {}, i32.add, local.tee {}]: "
        "() -> ({})",
        instance.getActiveContext().getEpilogues().size(),
        instance.getGlobalState().getDebugInfo().getFormattedLocation(addr_),
        local_offset_, immediate_, local_offset_, result.i32);

    return {next_, stack_pointer + 1};
}

Continuation2 I32LocalSubConstTeeTo::action2(Instance& instance,
                                             Value* stack_pointer) const {
    const uint32_t value =
        static_cast<uint32_t>(stack_pointer[source_offset_].i32);
    const Value result = static_cast<int32_t>(value - immediate_);
    stack_pointer[target_offset_] = result;
    stack_pointer[0] = result;

    TRACE_VERBOSE(
        "[{:3}] {}: [local.get {}, i32.const {}, i32.sub, local.tee {}]: "
        "() -> ({})",
        instance.getActiveContext().getEpilogues().size(),
        instance.getGlobalState().getDebugInfo().getFormattedLocation(addr_),
        source_offset_, immediate_, target_offset_, result.i32);

    return {next_, stack_pointer + 1};
}

Continuation2 I32LocalSubConstTee::action2(Instance& instance,
                                           Value* stack_pointer) const {
    Value result = stack_pointer[offset_] - immediate_;
    stack_pointer[offset_] = result;
    stack_pointer[0] = result;

    TRACE_VERBOSE(
        "[{:3}] {}: [local.get {}, i32.const {}, i32.sub, local.tee {}]: () -> "
        "({})",
        instance.getActiveContext().getEpilogues().size(),
        instance.getGlobalState().getDebugInfo().getFormattedLocation(addr_),
        offset_, immediate_, offset_, result.i32);

    return {next_, stack_pointer + 1};
}

} // namespace runtime::operations
