#pragma once

#include <variant>

#include "runtime/function.hpp"
#include "runtime/operations/builder.hpp"
#include "runtime/operations/operations.hpp"

namespace runtime::operations {

class Unreachable : public OperationBase {
public:
    Unreachable(const grammar::Unreachable& unreachable);

    Continuation action(Instance& instance) override;
    Continuation2 action2(Instance& instance,
                          Value* stack_pointer) const override;

    std::ptrdiff_t getStackEffect(
        const std::vector<grammar::FunctionType>& func_types) const override {
        return 0;
    }
};

class Nop : public TaggedOperation<Nop> {
public:
    Nop(const grammar::Nop& nop) : TaggedOperation<Nop>(nop.getAddress()) {}
    Nop(size_t addr) : TaggedOperation<Nop>(addr) {}

    void setAddress(size_t addr) { addr_ = addr; }

    Continuation2 action2(Instance&, Value* stack_pointer) const override {
        return {next_, stack_pointer};
    }

    std::ptrdiff_t getStackEffect(
        const std::vector<grammar::FunctionType>& func_types) const override {
        return 0;
    }
};

class Block : public TaggedOperation<Block> {
public:
    static Collector collect(const grammar::Block& inst, size_t stack_height,
                             Builder& builder);

    Continuation action(Instance& instance) override;
    Continuation2 action2(Instance& instance,
                          Value* stack_pointer) const override;

    std::ptrdiff_t
    getStackEffect(const std::vector<grammar::FunctionType>&) const override {
        return result_arity_;
    }

protected:
    Block() = default;

private:
    class Collector_ : public CollectorBase {
    public:
        Collector_(const std::vector<grammar::Instruction>& instructions,
                   const std::vector<grammar::FunctionType>& func_types,
                   size_t start_height, size_t result_arity, Operation block,
                   Operations& targets)
            : CollectorBase(instructions, func_types, start_height,
                            result_arity),
              block_(block), targets_(targets) {}

        Operation finish() override;

    private:
        Operation block_;
        Operations& targets_;
    };

    size_t result_arity_ = 0;
    Operation body_;
};

class Loop : public TaggedOperation<Loop> {
public:
    static Collector collect(const grammar::Loop& inst, size_t stack_height,
                             Builder& builder);

    Continuation action(Instance& instance) override;

    std::ptrdiff_t
    getStackEffect(const std::vector<grammar::FunctionType>&) const override {
        return result_arity_;
    }

    Operation getBody() const { return body_; }

protected:
    Loop() = default;

private:
    class Collector_ : public CollectorBase {
    public:
        Collector_(const std::vector<grammar::Instruction>& instructions,
                   const std::vector<grammar::FunctionType>& func_types,
                   size_t start_height, size_t result_arity, Operation loop,
                   Operations& targets)
            : CollectorBase(instructions, func_types, start_height,
                            result_arity),
              loop_(loop), targets_(targets) {}

        Operation finish() override;

    private:
        Operation loop_;
        Operations& targets_;
    };

    size_t result_arity_ = 0;
    Operation body_;
};

template <typename Derived, bool HAS_RESULT>
class IfThenBase : public TaggedOperation<Derived> {
public:
    template <typename... Args>
    static Collector collect(const grammar::IfElse& inst, size_t stack_height,
                             Builder& builder, Args&&... args) {
        assert(inst.hasResult() == HAS_RESULT);

        auto* if_then =
            arena_new<Derived>(builder.getArena(), std::forward<Args>(args)...);

        constexpr std::size_t result_arity = HAS_RESULT ? 1 : 0;
        const std::ptrdiff_t entry_height =
            static_cast<std::ptrdiff_t>(stack_height) + Derived::STACK_EFFECT;

        if (entry_height < 0) {
            fmt::println("oof: {} + {}",
                         static_cast<std::ptrdiff_t>(stack_height),
                         Derived::STACK_EFFECT);
        }
        assert(entry_height >= 0);

        if_then->next_ = builder.createPlaceholder(
            static_cast<size_t>(entry_height) + result_arity, result_arity);

        Operations& targets = builder.getTargets();
        targets.insert(targets.begin(), if_then->next_);

        return std::make_unique<Collector_>(
            inst.getThenExpr().getInstructions(), builder.getFuncTypes(),
            static_cast<size_t>(entry_height), result_arity, if_then, targets);
    }

    std::ptrdiff_t
    getStackEffect(const std::vector<grammar::FunctionType>&) const override {
        return Derived::STACK_EFFECT + (HAS_RESULT ? 1 : 0);
    }

protected:
    Operation then_;

private:
    class Collector_ : public CollectorBase {
    public:
        Collector_(const std::vector<grammar::Instruction>& instructions,
                   const std::vector<grammar::FunctionType>& func_types,
                   size_t start_height, size_t result_arity, Operation if_then,
                   Operations& targets)
            : CollectorBase(instructions, func_types, start_height,
                            result_arity),
              if_then_(if_then), targets_(targets) {}

        Operation finish() override {
            auto& op = if_then_->as<Derived>();

            add(op.next_);
            op.then_ = do_finish();

            targets_.erase(targets_.begin());
            return if_then_;
        }

    private:
        Operation if_then_;
        Operations& targets_;
    };
};

template <bool HAS_RESULT>
class IfThen : public IfThenBase<IfThen<HAS_RESULT>, HAS_RESULT> {
public:
    using Base = IfThenBase<IfThen<HAS_RESULT>, HAS_RESULT>;
    using Base::collect;

    static constexpr std::ptrdiff_t STACK_EFFECT = -1;

    static Continuation impl(IfThen& if_then, Instance& instance,
                             Operation next, Value cond);

    Continuation action(Instance& instance) override { std::abort(); }

    Continuation2 action2(Instance& instance,
                          Value* stack_pointer) const override;
};

template <typename Derived, bool HAS_RESULT>
class IfElseBase : public TaggedOperation<Derived> {
public:
    template <typename... Args>
    static std::array<Collector, 2> collect(const grammar::IfElse& inst,
                                            size_t stack_height,
                                            Builder& builder, Args&&... args) {
        assert(inst.hasResult() == HAS_RESULT);

        auto* if_else =
            arena_new<Derived>(builder.getArena(), std::forward<Args>(args)...);

        constexpr size_t result_arity = HAS_RESULT ? 1 : 0;
        const std::ptrdiff_t entry_height =
            static_cast<std::ptrdiff_t>(stack_height) + Derived::STACK_EFFECT;
        assert(entry_height >= 0);

        if_else->next_ = builder.createPlaceholder(
            static_cast<size_t>(entry_height) + result_arity, result_arity);

        Operations& targets = builder.getTargets();
        targets.insert(targets.begin(), if_else->next_);

        const auto& func_types = builder.getFuncTypes();

        return {std::make_unique<ThenCollector_>(
                    inst.getThenExpr().getInstructions(), func_types,
                    static_cast<size_t>(entry_height), result_arity, if_else,
                    targets),

                std::make_unique<ElseCollector_>(
                    inst.getElseExpr().getInstructions(), func_types,
                    static_cast<size_t>(entry_height), result_arity, if_else)};
    }

    std::ptrdiff_t
    getStackEffect(const std::vector<grammar::FunctionType>&) const override {
        return Derived::STACK_EFFECT + (HAS_RESULT ? 1 : 0);
    }

protected:
    Operation then_;
    Operation else_;

private:
    class ThenCollector_ : public CollectorBase {
    public:
        ThenCollector_(const std::vector<grammar::Instruction>& instructions,
                       const std::vector<grammar::FunctionType>& func_types,
                       size_t start_height, size_t result_arity, Derived* op,
                       Operations& targets)
            : CollectorBase(instructions, func_types, start_height,
                            result_arity),
              op_(op), targets_(targets) {}

        Operation finish() override {
            add(op_->next_);
            op_->then_ = do_finish();
            targets_.erase(targets_.begin());
            return op_;
        }

    private:
        Derived* op_;
        Operations& targets_;
    };

    class ElseCollector_ : public CollectorBase {
    public:
        ElseCollector_(const std::vector<grammar::Instruction>& instructions,
                       const std::vector<grammar::FunctionType>& func_types,
                       size_t start_height, size_t result_arity, Derived* op)
            : CollectorBase(instructions, func_types, start_height,
                            result_arity),
              op_(op) {}

        Operation finish() override {
            add(op_->next_);
            op_->else_ = do_finish();
            return nullptr;
        }

    private:
        Derived* op_;
    };
};

template <bool HAS_RESULT>
class IfElse : public IfElseBase<IfElse<HAS_RESULT>, HAS_RESULT> {
public:
    using Base = IfElseBase<IfElse<HAS_RESULT>, HAS_RESULT>;
    using Base::collect;

    static constexpr std::ptrdiff_t STACK_EFFECT = -1;

    Continuation action(Instance& instance) override { std::abort(); }
    Continuation2 action2(Instance& instance,
                          Value* stack_pointer) const override;
};

class Branch : public TaggedOperation<Branch> {
public:
    Branch(const grammar::Branch& branch, Operations& targets,
           size_t stack_height);

    Continuation action(Instance& instance) override;
    Continuation2 action2(Instance& instance,
                          Value* stack_pointer) const override;

    std::ptrdiff_t getStackEffect(
        const std::vector<grammar::FunctionType>& func_types) const override {
        return 0;
    }
};

class BranchIf : public TaggedOperation<BranchIf> {
public:
    static Continuation impl(BranchIf& br_if, Instance& instance,
                             Continuation next, Value cond);

    BranchIf(const grammar::BranchIf& br_if, Operations& targets,
             size_t stack_height);

    void setTarget(Operation target) { target_ = target; }

    Continuation action(Instance& instance) override;
    Continuation2 action2(Instance& instance,
                          Value* stack_pointer) const override;

    std::ptrdiff_t getStackEffect(
        const std::vector<grammar::FunctionType>& func_types) const override {
        /* TODO: This is false */
        return -1;
    }

private:
    Operation target_;
};

class BranchTable : public TaggedOperation<BranchTable> {
public:
    BranchTable(const grammar::BranchTable& br_table, Operations& targets,
                size_t stack_height);

    Continuation action(Instance& instance) override;
    Continuation2 action2(Instance& instance,
                          Value* stack_pointer) const override;

    std::ptrdiff_t getStackEffect(
        const std::vector<grammar::FunctionType>& func_types) const override {
        return -1;
    }

private:
    std::vector<uint32_t> label_indices_;
    Operations targets_;
};

class Call : public TaggedOperation<Call> {
public:
    Call(const grammar::Call& call, const grammar::FunctionType& func_types);
    Call(uint32_t func_idx, size_t addr, bool is_void);

    Continuation action(Instance& instance) override;
    Continuation2 action2(Instance& instance,
                          Value* stack_pointer) const override;

    std::ptrdiff_t getStackEffect(
        const std::vector<grammar::FunctionType>& func_types) const override {
        return stack_effect_;
    }

private:
    template <bool IS_VOID>
    class Epilogue_ : public TaggedOperation<Epilogue_<IS_VOID>> {
    public:
        Epilogue_(uint32_t func_idx, size_t addr)
            : TaggedOperation<Epilogue_>(addr), func_idx_(func_idx) {}

        Continuation action(Instance& instance) override {
            assert(false && "Use of deprecated Function!");
        }
        Continuation2 action2(Instance& instance,
                              Value* stack_pointer) const override;

    private:
        uint32_t func_idx_;
    };

    uint32_t func_idx_;
    std::ptrdiff_t stack_effect_;
    std::variant<Epilogue_<true>, Epilogue_<false>> epilogue_;

    friend class LocalAddConstCall;
    friend class LocalSubConstCall;
};

template <bool IS_VOID>
class CallIndirect : public TaggedOperation<CallIndirect<IS_VOID>> {
public:
    CallIndirect(const grammar::CallIndirect& call_indirect,
                 const grammar::FunctionType& func_type)
        : TaggedOperation<CallIndirect>(call_indirect.getAddress()),
          signature_(Function::signatureFromType(func_type)),
          stack_effect_(func_type.getStackEffect() - 1), epilogue_(*this) {
        assert(call_indirect.getTableIdx() == 0);
    }
    CallIndirect(size_t signature)
        : signature_(signature), stack_effect_(0), epilogue_(*this) {}

    Continuation action(Instance& instance) override {
        assert(false && "Use of deprecated Function!");
    }
    Continuation2 action2(Instance& instance,
                          Value* stack_pointer) const override;

    std::ptrdiff_t getStackEffect(
        const std::vector<grammar::FunctionType>& func_types) const override {
        return stack_effect_;
    }

private:
    class Epilogue : public TaggedOperation<Epilogue> {
    public:
        Epilogue(CallIndirect& parent) : parent_(parent) {}

        Continuation action(Instance& instance) override {
            assert(false && "Use of deprecated Function!");
        }
        Continuation2 action2(Instance& instance,
                              Value* stack_pointer) const override;

        CallIndirect& parent_;
    };

    size_t signature_;
    std::ptrdiff_t stack_effect_;
    Epilogue epilogue_;
};

class Return : public TaggedOperation<Return> {
public:
    Continuation action(Instance& instance) override;
    Continuation2 action2(Instance& instance,
                          Value* stack_pointer) const override;

    std::ptrdiff_t getStackEffect(
        const std::vector<grammar::FunctionType>& func_types) const override {
        return 0;
    }
};

} // namespace runtime::operations
