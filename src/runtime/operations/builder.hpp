#pragma once

#include "runtime/operations/operations.hpp"
#include <cassert>
#include <cstring>

namespace runtime::operations {

class CollectorBase;
using Collector = std::unique_ptr<CollectorBase>;

class Builder {
public:
    class Placeholder : public TaggedOperation<Placeholder> {
    public:
        Placeholder(size_t stack_height, size_t arity)
            : stack_height_(stack_height), arity_(arity) {}

        void addBranch(Operation branch, size_t stack_height) {
            const size_t drop =
                stack_height > stack_height_ ? stack_height - stack_height_ : 0;
            branches_.push_back({branch, drop});
        }

        Continuation2 action2(Instance&, Value* stack_pointer) const override {
            return {next_, stack_pointer};
        }

        Value* normalize(Value* stack_pointer,
                         const OperationBase* branch) const {
            size_t drop = 0;
            for (const BranchEntry& entry : branches_) {
                if (entry.branch == branch) {
                    drop = entry.drop;
                    break;
                }
            }

            Value* target = stack_pointer - drop;
            if (drop > 0 && arity_ > 0)
                std::memmove(target - arity_, stack_pointer - arity_,
                             arity_ * sizeof(Value));

            return target;
        }

        std::ptrdiff_t getStackEffect(const std::vector<grammar::FunctionType>&
                                          func_types) const override {
            return 0;
        }

        size_t getStackHeight() const { return stack_height_; }
        size_t getArity() const { return arity_; }

    private:
        struct BranchEntry {
            Operation branch;
            size_t drop;
        };

        size_t stack_height_;
        size_t arity_;
        std::vector<BranchEntry> branches_;
    };

    Builder(const std::vector<grammar::Instruction>& instructions,
            const std::vector<grammar::FunctionType>& func_types,
            std::ptrdiff_t expected_arity, std::size_t num_locals,
            std::pmr::polymorphic_allocator<std::byte>& arena,
            const std::vector<grammar::FunctionType>* function_types = nullptr)
        : instructions_(instructions), func_types_(func_types),
          expected_arity_(expected_arity), num_locals_(num_locals),
          arena_(arena), function_types_(function_types) {}

    virtual ~Builder() = default;

    Operation build();

    const std::vector<grammar::FunctionType>& getFuncTypes() const {
        return func_types_;
    }

    Operation createPlaceholder(size_t stack_height, size_t arity) {
        placeholders_.push_back(new Placeholder(stack_height, arity));
        return placeholders_.back();
    }

    std::ptrdiff_t getExpectedArity() { return expected_arity_; }
    std::size_t getNumLocals() { return num_locals_; }
    std::vector<Operation>& getTargets() { return targets_; }
    std::pmr::polymorphic_allocator<std::byte>& getArena() const {
        return arena_;
    }

    const grammar::FunctionType& getFunctionType(size_t func_idx) const {
        assert(function_types_ != nullptr);
        assert(func_idx < function_types_->size());
        return (*function_types_)[func_idx];
    }

private:
    static bool isNested(const grammar::Instruction& inst);
    static bool isNestedPair(const std::array<grammar::Instruction, 2>& vec);

    std::array<Collector, 2> createCollectors(const grammar::Instruction& inst,
                                              size_t stack_height);
    std::array<Collector, 2>
    createCollectors(const std::array<grammar::Instruction, 2>& vec,
                     size_t stack_height);

    const std::vector<grammar::Instruction>& instructions_;
    const std::vector<grammar::FunctionType>& func_types_;

    const std::ptrdiff_t expected_arity_;
    const std::size_t num_locals_;

    std::vector<Operation> targets_;
    std::vector<Operation> placeholders_;

    std::pmr::polymorphic_allocator<std::byte>& arena_;
    const std::vector<grammar::FunctionType>* function_types_;
};

class CollectorBase {
public:
    CollectorBase(const std::vector<grammar::Instruction>& instructions,
                  const std::vector<grammar::FunctionType>& func_types,
                  size_t start_height, size_t expected_arity)
        : target_height_(start_height + expected_arity),
          stack_height_(start_height), instructions_(instructions),
          func_types_(func_types) {}

    virtual ~CollectorBase() = default;

    virtual Operation finish() { return do_finish(); }

    virtual void add(Operation next);

    const std::vector<grammar::Instruction>& getInstructions() {
        return instructions_;
    }

    size_t getStackHeight() const { return stack_height_; }

protected:
    Operation do_finish();

    const size_t target_height_;
    size_t stack_height_;
    bool reachable_ = true;

private:
    const std::vector<grammar::Instruction>& instructions_;
    const std::vector<grammar::FunctionType>& func_types_;
    Operations operations_;
};

} // namespace runtime::operations
