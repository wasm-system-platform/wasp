#include "runtime/instance.hpp"
#include "runtime/operations/operations_control.hpp"

namespace runtime::operations {

template <bool HAS_RESULT>
class LocalGetIfThen
    : public IfThenBase<LocalGetIfThen<HAS_RESULT>, HAS_RESULT> {
public:
    using Base = IfThenBase<LocalGetIfThen<HAS_RESULT>, HAS_RESULT>;
    using Base::collect;

    static constexpr uint32_t OPCODE = 0x20'04;
    static constexpr std::ptrdiff_t STACK_EFFECT = 0;

    LocalGetIfThen(const grammar::LocalGet& local_get, size_t num_locals,
                   size_t stack_height)
        : local_offset_(static_cast<int32_t>(local_get.getIndex()) -
                        (static_cast<int32_t>(num_locals) +
                         static_cast<int32_t>(stack_height))) {
        this->addr_ = local_get.getAddress();
    }

    Continuation action(Instance& instance) override { std::abort(); }

    Continuation2 action2(Instance& instance,
                          Value* stack_pointer) const override {
        TRACE_VERBOSE("[{:3}] {}: [local.get {}, if]: () -> ()",
                      instance.getActiveContext().getEpilogues().size(),
                      this->getFormattedAddress(instance), local_offset_);

        if (stack_pointer[local_offset_].i32)
            return {this->then_, stack_pointer};

        return {this->next_, stack_pointer};
    }

private:
    int32_t local_offset_;
};

template <bool HAS_RESULT>
class LocalGetIfElse
    : public IfElseBase<LocalGetIfElse<HAS_RESULT>, HAS_RESULT> {
public:
    using Base = IfElseBase<LocalGetIfElse<HAS_RESULT>, HAS_RESULT>;
    using Base::collect;

    static constexpr uint16_t OPCODE = 0x20'04;
    static constexpr std::ptrdiff_t STACK_EFFECT = 0;

    LocalGetIfElse(const grammar::LocalGet& local_get, size_t num_locals,
                   size_t stack_height)
        : local_offset_(static_cast<int32_t>(local_get.getIndex()) -
                        (static_cast<int32_t>(num_locals) +
                         static_cast<int32_t>(stack_height))) {
        this->addr_ = local_get.getAddress();
    }

    Continuation action(Instance& instance) override { std::abort(); }
    Continuation2 action2(Instance& instance,
                          Value* stack_pointer) const override {
        TRACE_VERBOSE("[{:3}] {}: [local.get {}, if]: () -> ()",
                      instance.getActiveContext().getEpilogues().size(),
                      this->getFormattedAddress(instance), local_offset_);

        if (stack_pointer[local_offset_].i32)
            return {this->then_, stack_pointer};

        return {this->else_, stack_pointer};
    }

private:
    int32_t local_offset_;
};

} // namespace runtime::operations
