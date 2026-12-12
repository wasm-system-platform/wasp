#include <mutex>

#include "runtime/context_manager.hpp"
#include "runtime/kernel.hpp"
#include "runtime/operations/operations_control.hpp"

namespace runtime {

ContextManager& ContextManager::instance() {
    static const auto CONTEXT_MANAGER = std::make_shared<ContextManager>();
    return *CONTEXT_MANAGER;
}

Context& ContextManager::createEmpty() {
    uint32_t id = allocateContextId();
    contexts_[id] = std::make_shared<Context>(id);
    Context& ctxt = *contexts_[id];
    ctxt.setRunState(Context::RunState::rdy);
    return ctxt;
}

Errno ContextManager::createTrampoline(Kernel& kernel, uint32_t entry_func_idx,
                                       int32_t param1, uint32_t& out_id) {
    constexpr auto entry_signature = Function::Signature<void(int32_t)>();

    static const std::unique_ptr<operations::CallIndirect<true>> trampoline =
        std::make_unique<operations::CallIndirect<true>>(entry_signature);

    if (!kernel.functionExists(entry_func_idx, entry_signature)) {
        fmt::println("oof");
        return Errno::invalid;
    }

    Context& ctxt = createEmpty();
    out_id = ctxt.getId();

    Value* stack_pointer = ctxt.getStackPointer();
    stack_pointer[0] = param1;
    stack_pointer[1] = static_cast<int32_t>(entry_func_idx);
    ctxt.setStackPointer(stack_pointer + 2);

    ctxt.getEpilogues().push(nullptr);
    ctxt.getEpilogues().push(trampoline.get());
    ctxt.setRunState(Context::RunState::suspended);

    return Errno::success;
};

Errno ContextManager::destroyContext(uint32_t id) {
    if (id >= contexts_.size() || !contexts_[id])
        return Errno::invalid;

    freeContextId(id);
    return Errno::success;
}

Errno ContextManager::cloneContext(uint32_t id, uint32_t& clone_id_out) {
    if (id >= contexts_.size() || !contexts_[id])
        return Errno::invalid;

    Context& ctx = *contexts_[id];

    clone_id_out = allocateContextId();
    contexts_[clone_id_out] = std::make_shared<Context>(ctx, clone_id_out);

    return Errno::success;
}

Errno ContextManager::switchContext(Instance& instance, uint32_t next_id) {
    if (next_id >= contexts_.size() || !contexts_[next_id])
        return Errno::invalid;

    instance.setActiveContext(*contexts_[next_id]);
    return Errno::success;
}

uint32_t ContextManager::allocateContextId() {
    std::unique_lock lock(mutex_);

    uint32_t id;
    if (free_list_.empty()) {
        id = static_cast<uint32_t>(contexts_.size());
        contexts_.push_back({});
    } else {
        id = free_list_.top();
        free_list_.pop();
    }

    return id;
}

void ContextManager::freeContextId(uint32_t id) {
    std::unique_lock lock(mutex_);
    contexts_[id] = nullptr;
    free_list_.push(id);
}

} // namespace runtime
