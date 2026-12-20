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

template <bool IS_VOID>
Continuation2 Call::Epilogue_<IS_VOID>::action2(Instance& instance,
                                                Value* stack_pointer) const {
    Function& func = instance.getGlobalState().getFunction(func_idx_);

    TRACE("[{:3}] {}: ret",
          instance.getActiveContext().getEpilogues().size() + 1,
          getFormattedAddress(instance));

    if constexpr (IS_VOID)
        return {next_, func.leaveFrameVoid(stack_pointer)};
    else
        return {next_, func.leaveFrameNonVoid(stack_pointer)};
}

template <bool IS_VOID>
Continuation2 CallIndirect<IS_VOID>::action2(Instance& instance,
                                             Value* stack_pointer) const {
    const uint32_t element_idx = static_cast<uint32_t>(stack_pointer[-1].i32);

    std::vector<Function>& functions = instance.getGlobalState().getFunctions();
    std::vector<uint32_t>& indirections =
        instance.getGlobalState().getIndirections();

    if (element_idx >= indirections.size())
        return {OperationBase::trap(
                    instance,
                    fmt::format("call_indirect index '{}' out of bounds",
                                element_idx),
                    this->addr_),
                stack_pointer};

    if (indirections[element_idx] >= functions.size())
        return {OperationBase::trap(
                    instance,
                    fmt::format("call_indirect index '{}' out of bounds",
                                indirections[element_idx]),
                    this->addr_),
                stack_pointer};

    const uint32_t func_idx = indirections[element_idx];
    Function& func = functions[func_idx];
    if (signature_ != func.getSignature())
        return {
            OperationBase::trap(
                instance,
                fmt::format("call_indirect type mismatch: expected '{}' "
                            "but found '{}' at element {}",
                            func.getFormattedType(), signature_, element_idx),
                this->addr_),
            stack_pointer};

    Context& context = instance.getActiveContext();
    context.getEpilogues().push(&epilogue_);
    context.pushIndirectCall(func_idx);

    TRACE("[{:3}] {}: call_indirect: (element_idx={}) -> ()",
          context.getEpilogues().size(),
          instance.getGlobalState().getDebugInfo().getFormattedLocation(addr_),
          element_idx);

    return func.enterFrame2(stack_pointer - 1);
}

template <bool IS_VOID>
Continuation2
CallIndirect<IS_VOID>::Epilogue::action2(Instance& instance,
                                         Value* stack_pointer) const {
    Context& context = instance.getActiveContext();

    TRACE("[{:3}] {}: ret", context.getEpilogues().size(),
          instance.getGlobalState().getDebugInfo().getFormattedLocation(addr_));

    std::vector<Function>& functions = instance.getGlobalState().getFunctions();
    const uint32_t func_idx = context.popIndirectCall();
    Function& func = functions[func_idx];

    if constexpr (IS_VOID)
        return {parent_.next_, func.leaveFrameVoid(stack_pointer)};
    else
        return {parent_.next_, func.leaveFrameNonVoid(stack_pointer)};
}

} // namespace runtime::operations
