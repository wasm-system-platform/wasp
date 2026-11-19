#include "runtime/operations/operations_control.hpp"
#include "runtime/instance.hpp"
#include "runtime/operations/operations_control_impl.hpp"

namespace runtime {

/**********************/
/* Control Operations */
/**********************/

Unreachable::Unreachable(const grammar::Unreachable& unreachable)
    : OperationBase(unreachable.getAddress()) {}

Continuation Unreachable::action(Instance& instance) {
    TRACE_VERBOSE("unreachable");
    return trap(instance, "unreachable instruction reached", addr_);
}

Continuation Block::action(Instance& instance) {
    return body_->action(instance);
}

OperationBase::Collector
Block::collect(const grammar::Block& inst, Operations& targets,
               std::pmr::polymorphic_allocator<std::byte>& arena) {
    class Builder : public Block {
    public:
        Builder() {}
    };
    auto block = arena_new<Builder>(arena);
    block->next_ = arena_new<Nop>(arena, block->addr_);

    targets.insert(targets.begin(), block->next_);

    return std::make_unique<Collector>(inst.getInstruction(), block, targets);
}

Operation Block::Collector::finish() {
    add(block_->as<Block>().next_);
    block_->as<Block>().body_ = do_finish();
    targets_.erase(targets_.begin());
    return block_;
}

OperationBase::Collector
Loop::collect(const grammar::Loop& inst, Operations& targets,
              std::pmr::polymorphic_allocator<std::byte>& arena) {
    class Builder : public Loop {
    public:
        Builder() {}
    };
    auto loop = arena_new<Builder>(arena);
    loop->next_ = arena_new<Nop>(arena, loop->addr_);

    Operation start = arena_new<Nop>(arena, loop->addr_);
    targets.insert(targets.begin(), start);

    auto collector =
        std::make_unique<Collector>(inst.getInstruction(), loop, targets);
    collector->add(start);

    return collector;
}

Operation Loop::Collector::finish() {
    add(loop_->as<Loop>().next_);
    loop_->as<Loop>().body_ = do_finish();
    targets_.erase(targets_.begin());
    return loop_;
}

Continuation Loop::action(Instance& instance) {
    return body_->action(instance);
}

OperationBase::Collector
IfThen::collect(const grammar::IfElse& inst, Operations& targets,
                std::pmr::polymorphic_allocator<std::byte>& arena) {
    class Builder : public IfThen {
    public:
        Builder() {}
    };
    auto if_then = arena_new<Builder>(arena);
    if_then->next_ = arena_new<Nop>(arena, if_then->addr_);

    targets.insert(targets.begin(), if_then->next_);

    return std::make_unique<Collector>(inst.getThenExpr().getInstructions(),
                                       if_then, targets);
}

Operation IfThen::Collector::finish() {
    add(if_then_->as<IfThen>().next_);
    if_then_->as<IfThen>().then_ = do_finish();
    targets_.erase(targets_.begin());
    return if_then_;
}

Continuation IfThen::action(Instance& instance) {
    int32_t cond = instance.getActiveContext().pop().i32;
    return impl(*this, instance, next_, cond);
}

std::array<OperationBase::Collector, 2>
IfElse::collect(const grammar::IfElse& inst, Operations& targets,
                std::pmr::polymorphic_allocator<std::byte>& arena) {
    class Builder : public IfElse {
    public:
        Builder() {}
    };
    auto if_else = arena_new<Builder>(arena);
    if_else->next_ = arena_new<Nop>(arena, if_else->addr_);

    targets.insert(targets.begin(), if_else->next_);

    return {std::make_unique<ThenCollector>(
                inst.getThenExpr().getInstructions(), if_else, targets),
            std::make_unique<ElseCollector>(
                inst.getElseExpr().getInstructions(), if_else)};
}

Operation IfElse::ThenCollector::finish() {
    add(if_else_->as<IfElse>().next_);
    if_else_->as<IfElse>().then_ = do_finish();
    targets_.erase(targets_.begin());
    return if_else_;
}

Operation IfElse::ElseCollector::finish() {
    add(if_else_->as<IfElse>().next_);
    if_else_->as<IfElse>().else_ = do_finish();
    return nullptr;
}

Continuation IfElse::action(Instance& instance) {
    Value cond = instance.getActiveContext().getStack().pop();
    return impl(*this, instance, cond);
}

Branch::Branch(const grammar::Branch& branch, Operations& targets) {
    next_ = targets[branch.getLabelIdx()];
}

Continuation Branch::action(Instance& instance) {
    TRACE_VERBOSE("br --> {}",
                  next_ ? next_->getFormattedAddress(instance) : "end");
    return next_;
}

BranchIf::BranchIf(const grammar::BranchIf& br_if, Operations& targets)
    : TaggedOperation<BranchIf>(br_if.getAddress()),
      target_(targets[br_if.getLabelIdx()]) {}

Continuation BranchIf::action(Instance& instance) {
    Value cond = instance.getActiveContext().pop();
    return BranchIf::impl(*this, instance, next_, cond);
}

BranchTable::BranchTable(const grammar::BranchTable& br_table,
                         Operations& containers)
    : label_indices_(br_table.getLabelIndices()), targets_(containers) {}

Continuation BranchTable::action(Instance& instance) {
    uint32_t idx = static_cast<uint32_t>(instance.getActiveContext().pop().i32);
    if (idx >= label_indices_.size())
        idx = static_cast<uint32_t>(label_indices_.size()) - 1;

    uint32_t label_idx = label_indices_[idx];
    Continuation target = targets_[label_idx];

    TRACE_VERBOSE("br_table {} --> {}", label_idx,
                  target ? target->getFormattedAddress(instance) : "end");
    return target;
}

Call::Call(const grammar::Call& call)
    : Call(call.getFuncIdx(), call.getAddress()) {}
Call::Call(uint32_t func_idx, size_t addr)
    : TaggedOperation<Call>(addr), func_idx_(func_idx),
      epilogue_(func_idx, addr) {
    next_ = &epilogue_;
}

Continuation Call::action(Instance& instance) {
    Function& func = instance.getGlobalState().getFunction(func_idx_);
    instance.getActiveContext().getEpilogues().push(next_);

    TRACE("[{:3}] {}: call {} (sp=0x{:x})",
          instance.getActiveContext().getEpilogues().size(),
          instance.getGlobalState().getDebugInfo().getFormattedLocation(addr_),
          func_idx_, (uint32_t)instance.getGlobalState().getGlobal(0).i32);

    return func.enterFrame(instance.getActiveContext());
}

Call::Epilogue::Epilogue(uint32_t func_idx, size_t addr)
    : TaggedOperation<Epilogue>(addr), func_idx_(func_idx) {}

Continuation Call::Epilogue::action(Instance& instance) {
    TRACE("[{:3}] {}: ret {}",
          instance.getActiveContext().getEpilogues().size(),
          instance.getGlobalState().getDebugInfo().getFormattedLocation(addr_),
          func_idx_);

    Function& func = instance.getGlobalState().getFunction(func_idx_);
    func.leaveFrame(instance.getActiveContext());
    return next_;
}

CallIndirect::CallIndirect(const grammar::CallIndirect& call_indirect,
                           const std::vector<FunctionType>& func_types)
    : TaggedOperation<CallIndirect>(call_indirect.getAddress()),
      signature_(func_types[call_indirect.getTypeIdx()].getSignature()),
      epilogue_(*this) {
    assert(call_indirect.getTableIdx() == 0);
}

CallIndirect::CallIndirect(size_t signature)
    : signature_(signature), epilogue_(*this) {}

Continuation CallIndirect::action(Instance& instance) {
    Context& context = instance.getActiveContext();

    uint32_t element_idx = static_cast<uint32_t>(context.pop().i32);

    std::vector<Function>& functions = instance.getGlobalState().getFunctions();
    std::vector<uint32_t>& indirections =
        instance.getGlobalState().getIndirections();

    if (element_idx >= indirections.size()) {
        return trap(
            instance,
            fmt::format("call_indirect index '{}' out of bounds", element_idx),
            addr_);
    }

    if (functions.size() < indirections[element_idx]) {
        return trap(instance,
                    fmt::format("call_indirect index '{}' out of bounds",
                                indirections[element_idx]),
                    addr_);
    }

    uint32_t func_idx = indirections[element_idx];
    Function& func = functions[func_idx];
    if (signature_ != func.getSignature())
        return trap(instance,
                    fmt::format("call_indirect type mismatch: expected '{}' "
                                "but found '{}' at element {}",

                                func.getFormattedType(), signature_,
                                element_idx),
                    addr_);

    Context& ctxt = instance.getActiveContext();

    ctxt.getEpilogues().push(&epilogue_);
    ctxt.pushIndirectCall(func_idx);

    TRACE("[{:3}] {}: call_indirect: (element_idx={}) -> ()",
          instance.getActiveContext().getEpilogues().size(),
          instance.getGlobalState().getDebugInfo().getFormattedLocation(addr_),
          element_idx);

    return func.enterFrame(context);
}

Continuation CallIndirect::Epilogue::action(Instance& instance) {
    TRACE("[{:3}] {}: ret", instance.getActiveContext().getEpilogues().size(),
          instance.getGlobalState().getDebugInfo().getFormattedLocation(addr_));

    Context& ctxt = instance.getActiveContext();

    std::vector<Function>& functions = instance.getGlobalState().getFunctions();
    uint32_t func_idx = ctxt.popIndirectCall();
    Function& func = functions[func_idx];

    func.leaveFrame(instance.getActiveContext());
    return parent_.next_;
}

Continuation Return::action(Instance&) {
    TRACE_VERBOSE("return");
    return nullptr;
}

} // namespace runtime
