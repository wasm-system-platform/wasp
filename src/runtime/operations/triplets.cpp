#include "runtime/operations/triplets.hpp"
#include "runtime/instance.hpp"

namespace runtime::operations {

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

} // namespace runtime::operations
