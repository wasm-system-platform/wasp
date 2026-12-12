#include "runtime/operations/triplets.hpp"
#include "runtime/instance.hpp"
#include "runtime/operations/builder.hpp"

namespace runtime::operations {

Continuation2 I32LocalAddConstPush::action2(Instance& instance,
                                            Value* stack_pointer) const {
    const uint32_t value =
        static_cast<uint32_t>(stack_pointer[local_offset_].i32);
    stack_pointer[0] = static_cast<int32_t>(value + immediate_);

    TRACE_VERBOSE(
        "[{:3}] {}: [local.get {}, i32.const {}, i32.add]: () -> ({})",
        instance.getActiveContext().getEpilogues().size(),
        instance.getGlobalState().getDebugInfo().getFormattedLocation(addr_),
        local_offset_, immediate_, stack_pointer[0].i32);

    return {next_, stack_pointer + 1};
}

Continuation2 I32LocalIncrementPush::action2(Instance& instance,
                                             Value* stack_pointer) const {
    stack_pointer[0] = stack_pointer[local_offset_] + 1;
    TRACE_VERBOSE(
        "[{:3}] {}: [local.get {}, i32.const 1, i32.add]: () -> ({})",
        instance.getActiveContext().getEpilogues().size(),
        instance.getGlobalState().getDebugInfo().getFormattedLocation(addr_),
        local_offset_, stack_pointer[0].i32);
    return {next_, stack_pointer + 1};
}

Continuation I32LocalSetConstBranch::action(Instance& instance) {
    Context& ctxt = instance.getActiveContext();
    ctxt.setLocal(local_idx_, immediate_);
    return next_;
}

Continuation2 I32LocalSetConstBranch::action2(Instance& instance,
                                              Value* stack_pointer) const {
    stack_pointer[local_offset_] = immediate_;

    TRACE_VERBOSE(
        "[{:3}] {}: [i32.const {}, local.set {}, br]: () -> ()",
        instance.getActiveContext().getEpilogues().size(),
        instance.getGlobalState().getDebugInfo().getFormattedLocation(addr_),
        immediate_, local_offset_);

    if (next_ && next_->is<Builder::Placeholder>())
        stack_pointer =
            next_->as<Builder::Placeholder>().normalize(stack_pointer, this);

    return {next_, stack_pointer};
}

} // namespace runtime::operations
