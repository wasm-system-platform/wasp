#include <utility>

#include "runtime/handler.hpp"
#include "runtime/instance.hpp"
#include "runtime/interrupts.hpp"
#include "runtime/kernel.hpp"

namespace runtime {

/*********************/
/* Interrupt Handler */
/*********************/

operations::Continuation2 Interrupt::action2(Instance& instance,
                                             Value* stack_pointer) const {
    Context& interrupt_ctx = instance.getActiveContext();

    Kernel& kernel = instance.is<Kernel>() ? instance.as<Kernel>()
                                           : instance.as<Process>().getKernel();
    kernel.suspend(instance);

    Function& interrupt_handler =
        kernel.getGlobalState().getFunction(handler_idx_);

    uint32_t pid = instance.is<Kernel>() ? -1 : instance.as<Process>().getId();
    uint32_t port = static_cast<uint32_t>(stack_pointer[-1].i32);

    Value* suspended_stack_pointer = stack_pointer - 1;
    interrupt_ctx.setStackPointer(suspended_stack_pointer);

    Context& kernel_ctx = kernel.getActiveContext();

    Value* kernel_stack_pointer = kernel_ctx.getStackPointer();
    kernel_stack_pointer[0] = static_cast<int32_t>(pid);
    kernel_stack_pointer[1] = static_cast<int32_t>(port);
    kernel_ctx.getEpilogues().push(&epilogue_);

    controller_.disableInterrupts();
    operations::Continuation2 handler =
        interrupt_handler.enterFrame2(kernel_stack_pointer + 2);
    kernel_ctx.setStackPointer(handler.stack_pointer);

    return {handler.next, instance.is<Kernel>() ? handler.stack_pointer
                                                : suspended_stack_pointer};
}

operations::Continuation2
Interrupt::Epilogue::action2(Instance& instance, Value* stack_pointer) const {
    Kernel& kernel = instance.as<Kernel>();

    Function& interrupt_handler =
        kernel.getGlobalState().getFunction(parent_.handler_idx_);
    Value* kernel_stack_pointer =
        interrupt_handler.leaveFrameVoid(stack_pointer);
    kernel.getActiveContext().setStackPointer(kernel_stack_pointer);

    parent_.controller_.enableInterrupts();

    kernel.resume();

    return {nullptr, kernel_stack_pointer};
}

/*******************/
/* SysCall Handler */
/*******************/

operations::Continuation SysCall::action(Instance& instance) {
    Context& instance_ctxt = instance.getActiveContext();
    instance_ctxt.setRunState(Context::RunState::in_syscall);

    int32_t n = instance_ctxt.getLocal(0).i32;
    int32_t a1 = instance_ctxt.getLocal(1).i32;
    int32_t a2 = instance_ctxt.getLocal(2).i32;
    int32_t a3 = instance_ctxt.getLocal(3).i32;
    int32_t a4 = instance_ctxt.getLocal(4).i32;
    int32_t a5 = instance_ctxt.getLocal(5).i32;
    int32_t a6 = instance_ctxt.getLocal(6).i32;

    Kernel& kernel = instance.as<Process>().getKernel();
    kernel.suspend(instance);

    Context& kernel_ctxt = kernel.getActiveContext();
    kernel_ctxt.pushI32(static_cast<int32_t>(instance.as<Process>().getId()));
    kernel_ctxt.pushI32(n);
    kernel_ctxt.pushI32(a1);
    kernel_ctxt.pushI32(a2);
    kernel_ctxt.pushI32(a3);
    kernel_ctxt.pushI32(a4);
    kernel_ctxt.pushI32(a5);
    kernel_ctxt.pushI32(a6);

    kernel_ctxt.getEpilogues().push(&epilogue_);
    Function& syscall_handler =
        kernel.getGlobalState().getFunction(handler_idx_);

    return syscall_handler.enterFrame(kernel_ctxt);
}

operations::Continuation2 SysCall::action2(Instance& instance,
                                           Value* stack_pointer) const {
    Process& process = instance.as<Process>();
    Kernel& kernel = process.getKernel();
    Context& process_ctx = process.getActiveContext();

    const int32_t nr = stack_pointer[-7].i32;
    const int32_t arg0 = stack_pointer[-6].i32;
    const int32_t arg1 = stack_pointer[-5].i32;
    const int32_t arg2 = stack_pointer[-4].i32;
    const int32_t arg3 = stack_pointer[-3].i32;
    const int32_t arg4 = stack_pointer[-2].i32;
    const int32_t arg5 = stack_pointer[-1].i32;

    /* Keep the argument slots: the process's call epilogue will fold the
     * seven-argument frame down after the syscall result is written. */
    Value* process_stack_pointer = stack_pointer;
    process_ctx.setStackPointer(process_stack_pointer);
    process_ctx.setRunState(Context::RunState::in_syscall);

    kernel.suspend(process);

    Context& kernel_ctx = kernel.getActiveContext();
    Value* kernel_stack_pointer = kernel_ctx.getStackPointer();
    kernel_stack_pointer[0] = static_cast<int32_t>(process.getId());
    kernel_stack_pointer[1] = nr;
    kernel_stack_pointer[2] = arg0;
    kernel_stack_pointer[3] = arg1;
    kernel_stack_pointer[4] = arg2;
    kernel_stack_pointer[5] = arg3;
    kernel_stack_pointer[6] = arg4;
    kernel_stack_pointer[7] = arg5;

    kernel_ctx.getEpilogues().push(&epilogue_);

    Function& syscall_handler =
        kernel.getGlobalState().getFunction(handler_idx_);
    operations::Continuation2 handler =
        syscall_handler.enterFrame2(kernel_stack_pointer + 8);
    kernel_ctx.setStackPointer(handler.stack_pointer);

    return {handler.next, process_stack_pointer};
}

operations::Continuation SysCall::Epilogue::action(Instance& instance) {
    Kernel& kernel = instance.as<Kernel>();
    Context& kernel_ctxt = kernel.getActiveContext();
    int32_t result = kernel_ctxt.pop().i32;

    Function& syscall_handler =
        instance.getGlobalState().getFunction(parent_.handler_idx_);
    syscall_handler.leaveFrame(kernel_ctxt);

    Instance& proc = kernel.resume();
    Context& proc_ctxt = proc.getActiveContext();
    proc_ctxt.setRunState(Context::RunState::running);
    proc_ctxt.pushI32(result);

    if (!kernel.controller_->getInterruptsEnabled())
        fmt::println("warning: interrupts are still disabled after sys call");

    return nullptr;
}

operations::Continuation2
SysCall::Epilogue::action2(Instance& instance, Value* stack_pointer) const {
    Kernel& kernel = instance.as<Kernel>();
    Context& kernel_ctx = kernel.getActiveContext();

    const int32_t result = stack_pointer[-1].i32;

    Function& syscall_handler =
        kernel.getGlobalState().getFunction(parent_.handler_idx_);
    Value* kernel_stack_pointer =
        syscall_handler.leaveFrameVoid(stack_pointer) - 1;
    kernel_ctx.setStackPointer(kernel_stack_pointer);

    Instance& process = kernel.resume();
    Context& process_ctx = process.getActiveContext();
    Value* process_stack_pointer = process_ctx.getStackPointer();
    process_stack_pointer[0] = result;
    process_ctx.setStackPointer(process_stack_pointer + 1);
    process_ctx.setRunState(Context::RunState::running);

    if (!kernel.controller_->getInterruptsEnabled())
        fmt::println("warning: interrupts are still disabled after sys call");

    return {nullptr, kernel_stack_pointer};
}

/**********************/
/* PageFault Handler  */
/**********************/

operations::Continuation PageFault::action(Instance& instance) {
    // pop all arguments from the faulting instance
    Context& instance_ctx = instance.getActiveContext();
    int32_t access_type = instance_ctx.pop().i32;
    int32_t faulting_address = instance_ctx.pop().i32;

    uint32_t pid =
        instance.is<Kernel>() ? UINT32_MAX : instance.as<Process>().getId();

    Kernel& kernel = instance.is<Kernel>() ? instance.as<Kernel>()
                                           : instance.as<Process>().getKernel();
    kernel.suspend(instance);

    Context& kernel_ctx = kernel.getActiveContext();
    kernel_ctx.pushI32(pid);
    kernel_ctx.pushI32(faulting_address);
    kernel_ctx.pushI32(access_type);
    kernel_ctx.getEpilogues().push(&epilogue_);

    Function& page_fault_handler =
        kernel.getGlobalState().getFunction(handler_idx_);
    return page_fault_handler.enterFrame(kernel_ctx);
}

operations::Continuation2 PageFault::action2(Instance& instance,
                                             Value* stack_pointer) const {
    // pop all arguments from the faulting instance
    const int32_t faulting_address = stack_pointer[-2].i32;
    const int32_t access_type = stack_pointer[-1].i32;
    Value* suspended_stack_pointer = stack_pointer - 2;

    uint32_t pid =
        instance.is<Kernel>() ? UINT32_MAX : instance.as<Process>().getId();

    Kernel& kernel = instance.is<Kernel>() ? instance.as<Kernel>()
                                           : instance.as<Process>().getKernel();

    instance.getActiveContext().setStackPointer(suspended_stack_pointer);
    kernel.suspend(instance);

    Context& kernel_ctx = kernel.getActiveContext();
    Value* kernel_stack_pointer = kernel_ctx.getStackPointer();
    kernel_stack_pointer[0] = static_cast<int32_t>(pid);
    kernel_stack_pointer[1] = faulting_address;
    kernel_stack_pointer[2] = access_type;

    kernel_ctx.getEpilogues().push(&epilogue_);

    Function& page_fault_handler =
        kernel.getGlobalState().getFunction(handler_idx_);
    operations::Continuation2 handler =
        page_fault_handler.enterFrame2(kernel_stack_pointer + 3);
    kernel_ctx.setStackPointer(handler.stack_pointer);

    /* A userspace fault switches to the kernel context, so the run loop must
     * restore the saved userspace stack pointer and take the handler stack
     * from the kernel context.  A kernel fault keeps the current context and
     * can continue directly with the handler frame. */
    return {handler.next, instance.is<Kernel>() ? handler.stack_pointer
                                                : suspended_stack_pointer};
}

operations::Continuation PageFault::Epilogue::action(Instance& instance) {
    Kernel& kernel = instance.as<Kernel>();
    auto suspended_instance = kernel.resume();

    Context& kernel_ctxt = instance.getActiveContext();
    Function& page_fault_handler =
        instance.getGlobalState().getFunction(parent_.handler_idx_);
    page_fault_handler.leaveFrame(kernel_ctxt);

    if (suspended_instance.is<Process>() &&
        !kernel.controller_->getInterruptsEnabled())
        fmt::println("warning: interrupts are still disabled after page fault");

    return nullptr;
}

operations::Continuation2
PageFault::Epilogue::action2(Instance& instance, Value* stack_pointer) const {
    Kernel& kernel = instance.as<Kernel>();
    auto suspended_instance = kernel.resume();

    Function& page_fault_handler =
        instance.getGlobalState().getFunction(parent_.handler_idx_);
    stack_pointer = page_fault_handler.leaveFrameVoid(stack_pointer);

    if (suspended_instance.is<Process>() &&
        !kernel.controller_->getInterruptsEnabled())
        fmt::println("warning: interrupts are still disabled after page fault");

    return {nullptr, stack_pointer};
}

/******************/
/* Signal Handler */
/******************/

operations::Continuation Signal::action(Instance& instance) {
    assert(false && "Use of deprecated Function!");
    return nullptr;
}

operations::Continuation2 Signal::action2(Instance& instance,
                                          Value* stack_pointer) const {
    Kernel& kernel = instance.as<Kernel>();

    const uint32_t pid = static_cast<uint32_t>(stack_pointer[-3].i32);
    const uint32_t handler_idx = static_cast<uint32_t>(stack_pointer[-2].i32);
    const int32_t signal = stack_pointer[-1].i32;

    ProcessManager& proc_mgr = kernel.getProcessManager();
    std::shared_ptr<Process> proc;

    Errno result = proc_mgr.getProcess(pid, proc);
    if (result != Errno::success) {
        stack_pointer[0] = static_cast<int32_t>(result);
        fmt::println("wrong pid");
        return {nullptr, stack_pointer + 1};
    }

    /* Find process handler function. */
    std::vector<Function>& functions = proc->getGlobalState().getFunctions();
    std::vector<uint32_t>& indirections =
        proc->getGlobalState().getIndirections();

    if (handler_idx >= indirections.size() ||
        indirections[handler_idx] >= functions.size()) {
        stack_pointer[0] = static_cast<int32_t>(Errno::invalid);
        fmt::println("wrong handler addr");
        return {nullptr, stack_pointer + 1};
    }

    /* Handler must be of type (i32) -> (). */
    constexpr auto signature = Function::Signature<void(int32_t signum)>();

    Function& func = functions[indirections[handler_idx]];
    if (func.getSignature() != signature) {
        stack_pointer[0] = static_cast<int32_t>(Errno::invalid);
        fmt::println("wrong signature");
        return {nullptr, stack_pointer + 1};
    }

    /* Prepare process state for the signal handler call. */
    Context& proc_ctx = proc->getActiveContext();
    Value* process_stack_pointer = proc_ctx.getStackPointer();
    process_stack_pointer[0] = signal;

    operations::Continuation2 handler =
        func.enterFrame2(process_stack_pointer + 1);
    proc_ctx.setStackPointer(handler.stack_pointer);

    epilogues_.emplace_back(process_stack_pointer);
    proc_ctx.getEpilogues().push(&epilogues_.back());

    if (!kernel.controller_->getInterruptsEnabled())
        fmt::println("warning: interrupts are still disabled when signaling");

    /* Complete the kernel-side call with success while the handler runs. */
    stack_pointer[0] = static_cast<int32_t>(Errno::success);
    Value* kernel_stack_pointer = stack_pointer + 1;
    kernel.getActiveContext().setStackPointer(kernel_stack_pointer);

    /* Switch to process and call the handler function. */
    kernel.signal(*proc);
    return {handler.next, kernel_stack_pointer};
}

operations::Continuation Signal::Epilogue::action(Instance& instance) {
    assert(false && "Use of deprecated Function!");
    return nullptr;
}

operations::Continuation2 Signal::Epilogue::action2(Instance& instance,
                                                    Value*) const {
    Kernel& kernel = instance.as<Process>().getKernel();
    kernel.resume();
    return {nullptr, process_stack_pointer_};
}

} // namespace runtime
