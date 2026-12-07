#pragma once

#include "runtime/operations/operations_control.hpp"
#include "runtime/operations/operations_impl.hpp"

namespace runtime::operations {

template <>
inline Continuation IfThen<true>::impl(IfThen& if_then, Instance& instance,
                                       Operation next, Value cond) {
    if (cond.i32)
        return if_then.then_->action(instance);

    return next->action(instance);
}

template <>
inline Continuation IfThen<false>::impl(IfThen& if_then, Instance& instance,
                                        Operation next, Value cond) {
    if (cond.i32)
        return if_then.then_->action(instance);

    return next->action(instance);
}

template <bool HAS_VALUE>
Continuation2 IfThen<HAS_VALUE>::action2(Instance& instance,
                                         Value* stack_pointer) const {
    stack_pointer -= 1;
    TRACE_VERBOSE("[{:3}] {}: if: (cond={}) -> ()",
                  instance.getActiveContext().getEpilogues().size(),
                  instance.getGlobalState().getDebugInfo().getFormattedLocation(
                      this->addr_),
                  stack_pointer[0].i32);
    return {stack_pointer[0].i32 ? this->then_ : this->next_, stack_pointer};
}

template <bool HAS_VALUE>
Continuation2 IfElse<HAS_VALUE>::action2(Instance& instance,
                                         Value* stack_pointer) const {
    stack_pointer -= 1;
    TRACE_VERBOSE("[{:3}] {}: if: (cond={}) -> ()",
                  instance.getActiveContext().getEpilogues().size(),
                  instance.getGlobalState().getDebugInfo().getFormattedLocation(
                      this->addr_),
                  stack_pointer[0].i32);
    return {stack_pointer[0].i32 ? this->then_ : this->else_, stack_pointer};
}

inline Continuation BranchIf::impl(BranchIf& br_if, Instance& instance,
                                   Continuation next, Value cond) {
    (void)instance;

    TRACE_VERBOSE("[{:3}] {}: br_if --> {}: (cond={}) -> ()",
                  instance.getActiveContext().getEpilogues().size(),
                  instance.getGlobalState().getDebugInfo().getFormattedLocation(
                      br_if.addr_),
                  br_if.target_->getFormattedAddress(instance), cond.i32);

    if (cond.i32)
        return br_if.target_->action(instance);

    return next;
}

} // namespace runtime::operations
