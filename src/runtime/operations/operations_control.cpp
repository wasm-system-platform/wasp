#include "runtime/operations/operations_control.hpp"
#include "runtime/instance.hpp"
#include "runtime/operations/operations_control_impl.hpp"

namespace runtime::operations {

/**********************/
/* Control Operations */
/**********************/

Unreachable::Unreachable(const grammar::Unreachable& unreachable)
    : OperationBase(unreachable.getAddress()) {}

Continuation Unreachable::action(Instance& instance) {
    TRACE_VERBOSE("unreachable");
    return trap(instance, "unreachable instruction reached", addr_);
}

Continuation2 Unreachable::action2(Instance& instance,
                                   Value* stack_pointer) const {
    TRACE("[{:3}] {}: unreachable",
          instance.getActiveContext().getEpilogues().size(),
          getFormattedAddress(instance));

    return {trap(instance, "unreachable instruction reached", addr_),
            stack_pointer};
}

Continuation Block::action(Instance& instance) {
    return body_->action(instance);
}

Continuation2 Block::action2(Instance& instance, Value* stack_pointer) const {
    TRACE("[{:3}] {}: block", instance.getActiveContext().getEpilogues().size(),
          getFormattedAddress(instance));
    return {body_, stack_pointer};
}

Collector Block::collect(const grammar::Block& inst, size_t stack_height,
                         const std::vector<grammar::FunctionType>& func_types,
                         Operations& targets,
                         std::pmr::polymorphic_allocator<std::byte>& arena) {
    class Constructor : public Block {
    public:
        Constructor() {}
    };
    auto block = arena_new<Constructor>(arena);
    block->next_ = arena_new<Nop>(arena, block->addr_);

    targets.insert(targets.begin(), block->next_);

    return std::make_unique<Collector_>(inst.getInstruction(), func_types,
                                        stack_height, block, targets);
}

Operation Block::Collector_::finish() {
    add(block_->as<Block>().next_);
    block_->as<Block>().body_ = do_finish();
    targets_.erase(targets_.begin());
    return block_;
}

Collector Loop::collect(const grammar::Loop& inst, size_t stack_height,
                        Builder& builder) {
    class Constructor : public Loop {
    public:
        Constructor() {}
    };

    auto loop = arena_new<Constructor>(builder.getArena());
    loop->next_ = builder.createPlaceholder();

    Operation start = builder.createPlaceholder();
    Operations& targets = builder.getTargets();
    targets.insert(targets.begin(), start);

    auto collector = std::make_unique<Collector_>(inst.getInstruction(),
                                                  builder.getFuncTypes(),
                                                  stack_height, loop, targets);
    collector->add(start);

    return collector;
}

Operation Loop::Collector_::finish() {
    add(loop_->as<Loop>().next_);
    loop_->as<Loop>().body_ = do_finish();
    targets_.erase(targets_.begin());
    return loop_;
}

Continuation Loop::action(Instance& instance) {
    return body_->action(instance);
}

Branch::Branch(const grammar::Branch& branch, Operations& targets) {
    next_ = targets[branch.getLabelIdx()];
    if (next_->is<Builder::Placeholder>())
        next_->as<Builder::Placeholder>().addBranch(this);
}

Continuation Branch::action(Instance& instance) {
    TRACE_VERBOSE("br --> {}",
                  next_ ? next_->getFormattedAddress(instance) : "end");
    return next_;
}

Continuation2 Branch::action2(Instance& instance, Value* stack_pointer) const {
    TRACE("[{:3}] {}: br --> {}",
          instance.getActiveContext().getEpilogues().size(),
          getFormattedAddress(instance),
          next_ ? next_->getFormattedAddress(instance) : "end");

    return {next_, stack_pointer};
}

BranchIf::BranchIf(const grammar::BranchIf& br_if, Operations& targets)
    : TaggedOperation<BranchIf>(br_if.getAddress()),
      target_(targets[br_if.getLabelIdx()]) {
    /* Loops use placeholders that are patched after the body is built. Block
     * targets are already concrete end markers. */
    if (target_->is<Builder::Placeholder>())
        target_->as<Builder::Placeholder>().addBranch(this);
}

Continuation BranchIf::action(Instance& instance) {
    Value cond = instance.getActiveContext().pop();
    return BranchIf::impl(*this, instance, next_, cond);
}

Continuation2 BranchIf::action2(Instance& instance,
                                Value* stack_pointer) const {
    TRACE_VERBOSE("[{:3}] {}: br_if {}: ({}, *) -> ()",
                  instance.getActiveContext().getEpilogues().size(),
                  instance.getGlobalState().getDebugInfo().getFormattedLocation(
                      this->addr_),
                  target_->getFormattedAddress(instance),
                  stack_pointer[-1].i32);

    if (stack_pointer[-1].i32)
        return {target_, stack_pointer - 1};

    return {next_, stack_pointer - 1};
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

Continuation2 BranchTable::action2(Instance& instance,
                                   Value* stack_pointer) const {
    uint32_t idx = static_cast<uint32_t>(stack_pointer[-1].i32);
    if (idx >= label_indices_.size())
        idx = static_cast<uint32_t>(label_indices_.size()) - 1;

    const uint32_t label_idx = label_indices_[idx];
    const Operation target = targets_[label_idx];

    TRACE("[{:3}] {}: br_table {} --> {}",
          instance.getActiveContext().getEpilogues().size(),
          getFormattedAddress(instance), label_idx,
          target ? target->getFormattedAddress(instance) : "end");

    return {target, stack_pointer - 1};
}

Call::Call(const grammar::Call& call, std::ptrdiff_t stack_effect)
    : Call(call.getFuncIdx(), call.getAddress(), stack_effect) {}
Call::Call(uint32_t func_idx, size_t addr, std::ptrdiff_t stack_effect)
    : TaggedOperation<Call>(addr), func_idx_(func_idx),
      stack_effect_(stack_effect), epilogue_(func_idx, addr) {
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

Continuation2 Call::action2(Instance& instance, Value* stack_pointer) const {
    Context& context = instance.getActiveContext();

    TRACE("[{:3}] {}: call {}",
          instance.getActiveContext().getEpilogues().size(),
          instance.getGlobalState().getDebugInfo().getFormattedLocation(addr_),
          func_idx_);

    Function& func = instance.getGlobalState().getFunction(func_idx_);
    context.getEpilogues().push(next_);
    return func.enterFrame2(stack_pointer);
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

Continuation2 Call::Epilogue::action2(Instance& instance,
                                      Value* stack_pointer) const {
    Function& func = instance.getGlobalState().getFunction(func_idx_);

    TRACE("[{:3}] {}: ret",
          instance.getActiveContext().getEpilogues().size() + 1,
          getFormattedAddress(instance));

    return {next_, func.leaveFrame2(stack_pointer)};
}

CallIndirect::CallIndirect(const grammar::CallIndirect& call_indirect,
                           const std::vector<grammar::FunctionType>& func_types)
    : TaggedOperation<CallIndirect>(call_indirect.getAddress()),
      signature_(
          Function::signatureFromType(func_types[call_indirect.getTypeIdx()])),
      stack_effect_(func_types[call_indirect.getTypeIdx()].getStackEffect() -
                    1),
      epilogue_(*this) {
    assert(call_indirect.getTableIdx() == 0);
}

CallIndirect::CallIndirect(size_t signature)
    : signature_(signature), stack_effect_(0), epilogue_(*this) {}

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

Continuation2 CallIndirect::action2(Instance& instance,
                                    Value* stack_pointer) const {
    const uint32_t element_idx = static_cast<uint32_t>(stack_pointer[-1].i32);

    std::vector<Function>& functions = instance.getGlobalState().getFunctions();
    std::vector<uint32_t>& indirections =
        instance.getGlobalState().getIndirections();

    if (element_idx >= indirections.size())
        return {trap(instance,
                     fmt::format("call_indirect index '{}' out of bounds",
                                 element_idx),
                     addr_),
                stack_pointer};

    if (indirections[element_idx] >= functions.size())
        return {trap(instance,
                     fmt::format("call_indirect index '{}' out of bounds",
                                 indirections[element_idx]),
                     addr_),
                stack_pointer};

    const uint32_t func_idx = indirections[element_idx];
    Function& func = functions[func_idx];
    if (signature_ != func.getSignature())
        return {
            trap(instance,
                 fmt::format("call_indirect type mismatch: expected '{}' "
                             "but found '{}' at element {}",
                             func.getFormattedType(), signature_, element_idx),
                 addr_),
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

Continuation2 CallIndirect::Epilogue::action2(Instance& instance,
                                              Value* stack_pointer) const {
    Context& context = instance.getActiveContext();

    TRACE("[{:3}] {}: ret", context.getEpilogues().size(),
          instance.getGlobalState().getDebugInfo().getFormattedLocation(addr_));

    std::vector<Function>& functions = instance.getGlobalState().getFunctions();
    const uint32_t func_idx = context.popIndirectCall();
    Function& func = functions[func_idx];

    return {parent_.next_, func.leaveFrame2(stack_pointer)};
}

Continuation Return::action(Instance&) {
    TRACE_VERBOSE("return");
    return nullptr;
}

Continuation2 Return::action2(Instance& instance, Value* stack_pointer) const {
    TRACE("[{:3}] {}: return",
          instance.getActiveContext().getEpilogues().size(),
          getFormattedAddress(instance));
    return {nullptr, stack_pointer};
}

} // namespace runtime::operations
