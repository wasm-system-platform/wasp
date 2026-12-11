#pragma once

#include "runtime/operations/operations.hpp"
#include <cassert>

namespace runtime::operations {

class CollectorBase;
using Collector = std::unique_ptr<CollectorBase>;

class Builder {
public:
    class Placeholder : public TaggedOperation<Placeholder> {
    public:
        void addSource(Operation source) { sources_.push_back(source); }
        void addBranch(Operation branch) { branches_.push_back(branch); }

        virtual Continuation2 action2(Instance&, Value*) const override {
            for (const auto source : sources_) {
                fmt::println("oof: {}", source->getName());
            }
            assert(false && "This instruction should have been replaced!");
        }

        std::ptrdiff_t getStackEffect(const std::vector<grammar::FunctionType>&
                                          func_types) const override {
            return 0;
        }

        const std::vector<Operation>& getSources() const { return sources_; }
        const std::vector<Operation>& getBranches() const { return branches_; }

    private:
        std::vector<Operation> sources_;
        std::vector<Operation> branches_;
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

    Operation createPlaceholder() {
        placeholders_.push_back(new Placeholder());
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

    void skipPlaceholders();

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

private:
    const std::vector<grammar::Instruction>& instructions_;
    const std::vector<grammar::FunctionType>& func_types_;
    Operations operations_;
};

} // namespace runtime::operations
