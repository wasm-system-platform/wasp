#include "runtime/operations/operations_variable.hpp"
#include "runtime/instance.hpp"
#include "runtime/operations/operations_variable_impl.hpp"

namespace runtime::operations {

Continuation2 LocalGet::action2(Instance& instance,
                                Value* stack_pointer) const {
    stack_pointer[0] = stack_pointer[local_offset_];
    TRACE_VERBOSE(
        "[{:3}] {}: local.get {}: () -> (i32={}, i64={})",
        instance.getActiveContext().getEpilogues().size(),
        instance.getGlobalState().getDebugInfo().getFormattedLocation(addr_),
        local_offset_, stack_pointer[0].i32, stack_pointer[0].i64);
    return {next_, stack_pointer + 1};
}

Continuation2 LocalSet::action2(Instance& instance,
                                Value* stack_pointer) const {
    stack_pointer[local_offset_] = stack_pointer[-1];
    TRACE_VERBOSE(
        "[{:3}] {}: local.set {}: (i32={}, i64={}) -> ()",
        instance.getActiveContext().getEpilogues().size(),
        instance.getGlobalState().getDebugInfo().getFormattedLocation(addr_),
        local_offset_, stack_pointer[-1].i32, stack_pointer[-1].i64);
    return {next_, stack_pointer - 1};
}

Continuation2 LocalTee::action2(Instance& instance,
                                Value* stack_pointer) const {
    stack_pointer[local_offset_] = stack_pointer[-1];
    TRACE_VERBOSE(
        "[{:3}] {}: local.tee {}: (i32={}, i64={}) -> (i32={}, i64={})",
        instance.getActiveContext().getEpilogues().size(),
        instance.getGlobalState().getDebugInfo().getFormattedLocation(addr_),
        local_offset_, stack_pointer[-1].i32, stack_pointer[-1].i64,
        stack_pointer[-1].i32, stack_pointer[-1].i64);
    return {next_, stack_pointer};
}

GlobalGet::GlobalGet(const grammar::GlobalGet& global_get)
    : global_idx_(global_get.getGlobalIdx()) {}

Continuation GlobalGet::action(Instance& instance) {
    Value i = instance.getGlobalState().getGlobal(global_idx_);
    instance.getActiveContext().push(i);
    TRACE_VERBOSE("global.get {}: () -> ({})", global_idx_, i.i64);
    return next_;
}

Continuation2 GlobalGet::action2(Instance& instance,
                                 Value* stack_pointer) const {
    const Value value = instance.getGlobalState().getGlobal(global_idx_);

    TRACE("[{:3}] {}: global.get {}: () -> ({})",
          instance.getActiveContext().getEpilogues().size(),
          getFormattedAddress(instance), global_idx_, value.i64);

    stack_pointer[0] = value;
    return {next_, stack_pointer + 1};
}

GlobalSet::GlobalSet(const grammar::GlobalSet& global_set)
    : global_idx_(global_set.getGlobalIdx()) {}

Continuation GlobalSet::action(Instance& instance) {
    Value i = instance.getActiveContext().pop();
    instance.getGlobalState().setGlobal(global_idx_, i);
    TRACE_VERBOSE("global.set {}: ({}) -> ()", global_idx_, i.i64);
    return next_;
}

Continuation2 GlobalSet::action2(Instance& instance,
                                 Value* stack_pointer) const {
    const Value value = stack_pointer[-1];
    instance.getGlobalState().setGlobal(global_idx_, value);

    TRACE("[{:3}] {}: global.set {}: ({}) -> ()",
          instance.getActiveContext().getEpilogues().size(),
          getFormattedAddress(instance), global_idx_, value.i64);

    return {next_, stack_pointer - 1};
}

} // namespace runtime::operations
