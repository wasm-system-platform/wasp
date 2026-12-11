#include "runtime/operations/operations.hpp"

namespace runtime::operations {

class I32LocalAddConstPush : public TaggedOperation<I32LocalAddConstPush> {
public:
    static constexpr uint32_t OPCODE = 0x20'41'6A;

    I32LocalAddConstPush(const grammar::LocalGet& get,
                         const grammar::I32Const& immediate, size_t num_locals,
                         size_t stack_height)
        : TaggedOperation<I32LocalAddConstPush>(get.getAddress()),
          local_offset_(static_cast<int32_t>(get.getIndex()) -
                        (static_cast<int32_t>(num_locals) +
                         static_cast<int32_t>(stack_height))),
          immediate_(immediate.getVal()) {}

    Continuation2 action2(Instance& instance,
                          Value* stack_pointer) const override;

    std::ptrdiff_t getStackEffect(
        const std::vector<grammar::FunctionType>& func_types) const override {
        return 1;
    }

private:
    int32_t local_offset_;
    int32_t immediate_;
};

class I32LocalIncrementPush : public TaggedOperation<I32LocalIncrementPush> {
public:
    static constexpr uint32_t OPCODE = 0x20'41'6A;

    I32LocalIncrementPush(const grammar::LocalGet& get, size_t num_locals,
                          size_t stack_height)
        : TaggedOperation<I32LocalIncrementPush>(get.getAddress()),
          local_offset_(static_cast<int32_t>(get.getIndex()) -
                        (static_cast<int32_t>(num_locals) +
                         static_cast<int32_t>(stack_height))) {}

    Continuation2 action2(Instance& instance,
                          Value* stack_pointer) const override;

    std::ptrdiff_t getStackEffect(
        const std::vector<grammar::FunctionType>& func_types) const override {
        return 1;
    }

private:
    int32_t local_offset_;
};

class I32LocalSetConstBranch : public TaggedOperation<I32LocalSetConstBranch> {
public:
    static constexpr uint32_t OPCODE = 0x41'21'0C;

    I32LocalSetConstBranch(const grammar::I32Const& immediate,
                           const grammar::LocalSet& set,
                           const grammar::Branch& branch, Operations& targets,
                           size_t num_locals, size_t stack_height)
        : TaggedOperation<I32LocalSetConstBranch>(immediate.getAddress()),
          immediate_(immediate.getVal()), local_idx_(set.getIndex()),
          local_offset_(static_cast<int32_t>(set.getIndex()) -
                        (static_cast<int32_t>(num_locals) +
                         static_cast<int32_t>(stack_height))) {
        next_ = targets[branch.getLabelIdx()];
    }

    Continuation action(Instance& instance) override;
    Continuation2 action2(Instance& instance,
                          Value* stack_pointer) const override;

    std::ptrdiff_t getStackEffect(
        const std::vector<grammar::FunctionType>& func_types) const override {
        return 0;
    }

private:
    int32_t immediate_;
    uint32_t local_idx_;
    int32_t local_offset_;
};

} // namespace runtime::operations
