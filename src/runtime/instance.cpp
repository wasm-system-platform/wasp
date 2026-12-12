#include <fmt/format.h>

#include "runtime/context_manager.hpp"
#include "runtime/instance.hpp"
#include "runtime/operations/operations_control.hpp"

namespace runtime {

Expected<std::shared_ptr<Instance>>
Instance::create(const grammar::Module& module,
                 std::unordered_map<std::string, Function>&& imports) {
    Expected<GlobalState> store_exp =
        GlobalState::create(module, std::move(imports));
    if (!store_exp)
        return Unexpected(PROPAGATE(store_exp));

    Expected<std::shared_ptr<Exports>> exports_exp = createExports(module);
    if (!exports_exp)
        return Unexpected(PROPAGATE(exports_exp));

    return std::make_shared<Instance>(
        Instance(std::move(*store_exp), *exports_exp, module));
}

Expected<void> Instance::call(const std::string& name) {
    constexpr auto signature = Function::Signature<void()>();

    Expected<void> result = do_call(name, signature);
    if (!result)
        return Unexpected(PROPAGATE(result));

    return {};
};

Expected<void> Instance::call(const std::string& name, int32_t a) {
    ContextManager& ctxt_manager = ContextManager::instance();
    Context& ctxt = ctxt_manager.createEmpty();
    active_context_ = &ctxt;
    Value* stack_pointer =
        const_cast<Value*>(active_context_->getStack().data());
    stack_pointer[0] = a;
    active_context_->getStack().resize(1);
    active_context_->setStackPointer(stack_pointer + 1);

    constexpr auto signature = Function::Signature<void(int32_t)>();

    Expected<void> result = do_call(name, signature);
    if (!result)
        return Unexpected(PROPAGATE(result));

    active_context_ = nullptr;
    ctxt_manager.destroyContext(ctxt.getId());
    return {};
}

Expected<void> Instance::call(const std::string& name, int32_t a, int32_t b) {
    Value* stack_pointer =
        const_cast<Value*>(active_context_->getStack().data());
    stack_pointer[0] = a;
    stack_pointer[1] = b;
    active_context_->getStack().resize(2);
    active_context_->setStackPointer(stack_pointer + 2);

    constexpr auto signature = Function::Signature<void(int32_t, int32_t)>();

    Expected<void> result = do_call(name, signature);
    if (!result)
        return Unexpected(PROPAGATE(result));

    return {};
}

Expected<int32_t> Instance::callRet(const std::string& name, int32_t a,
                                    int32_t b) {
    ContextManager& ctxt_manager = ContextManager::instance();
    Context& ctxt = ctxt_manager.createEmpty();
    active_context_ = &ctxt;
    Value* stack_pointer =
        const_cast<Value*>(active_context_->getStack().data());
    stack_pointer[0] = a;
    stack_pointer[1] = b;
    active_context_->getStack().resize(2);
    active_context_->setStackPointer(stack_pointer + 2);

    constexpr auto signature = Function::Signature<int32_t(int32_t, int32_t)>();

    Expected<void> result = do_call(name, signature);
    if (!result)
        return Unexpected(PROPAGATE(result));

    return active_context_->getStack().data()->i32;
}

Expected<std::shared_ptr<Instance::Exports>>
Instance::createExports(const grammar::Module& module) {
    grammar::TypeSection type_section = module.getTypeSection();
    grammar::ImportSection import_section = module.getImportSection();
    grammar::FunctionSection function_section = module.getFunctionSection();
    grammar::ExportSection export_section = module.getExportSection();

    const std::pmr::vector<uint32_t>& type_indices =
        function_section.getTypes();

    std::shared_ptr<Exports> exports = std::make_shared<Exports>();
    for (const auto& func : export_section.getFunctionExports()) {
        uint32_t type_index =
            type_indices[func.getIdx() -
                         import_section.getFunctionImports().size()];

        Expected<grammar::FunctionType> func_type_exp =
            type_section.getFunctionType(type_index);
        if (!func_type_exp)
            return Unexpected(PROPAGATE(func_type_exp));
        const grammar::FunctionType& func_type = *func_type_exp;

        size_t signature = Function::signatureFromType(func_type);
        exports->emplace(func.getName(),
                         Export{func.getIdx(), func_type, signature});
    }

    return exports;
}

Instance::Instance(GlobalState&& global_state,
                   std::shared_ptr<Exports>& exports,
                   const grammar::Module& module)
    : exports_(exports), global_state_(std::move(global_state)) {

    if (module.hasStartSection()) {
        ContextManager& ctxt_manager = ContextManager::instance();
        Context& ctxt = ctxt_manager.createEmpty();
        active_context_ = &ctxt;

        uint32_t start_idx = module.getStartSection().getFunctionIdx();
        operations::Call call(start_idx, UINT32_MAX, true);
        run(call);

        active_context_ = nullptr;
        ctxt_manager.destroyContext(ctxt.getId());
    }
}

Expected<void> Instance::do_call(const std::string& name, size_t signature) {
    auto it = exports_->find(name);
    if (it == exports_->end())
        return Unexpected(ERROR(fmt::format(
            "call failed: function '{}' is not exported by the module", name)));
    const Export& exp = it->second;

    if (exp.signature != signature) {
        return Unexpected(ERROR(
            fmt::format("call failed: signature mismatch when invoking '{}';  "
                        "expected signature '{}' but found '{}'",
                        name, signature, exp.func_type.toString())));
    }

    if (active_context_->getRunState() != Context::RunState::rdy)
        return Unexpected(
            ERROR("call failed: stack is not in a runnable state"));

    operations::Call call(exp.func_idx, UINT32_MAX,
                          Function::isVoid(signature));
    run(call);

    return {};
}

void Instance::run(operations::OperationBase& entry) {
    assert(active_context_);
    Context::RunState state = active_context_->getRunState();

    assert(state == Context::RunState::rdy);
    active_context_->setRunState(Context::RunState::running);
    active_context_->getEpilogues().push(nullptr);

    Stack& stack = active_context_->getStack();
    operations::Continuation2 continuation =
        entry.action2(*this, const_cast<Value*>(stack.data() + stack.size()));

    while (continuation.next) {
        continuation =
            continuation.next->action2(*this, continuation.stack_pointer);

        // check for epilogues
        if (!continuation.next)
            continuation.next = active_context_->getEpilogues().pop();
    }

    assert(active_context_->getEpilogues().size() == 0);

    // reset program
    active_context_->getEpilogues().push(nullptr);
    active_context_->setRunState(Context::RunState::rdy);
}

} // namespace runtime
