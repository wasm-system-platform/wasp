#include "runtime/process_manager.hpp"
#include "runtime/context_manager.hpp"
#include "runtime/interrupts.hpp"
#include "runtime/kernel.hpp"
#include <cassert>
#include <mutex>

namespace runtime {

using hw::mem::VIRT_MEMORY;

Errno ProcessManager::createProcess(Instance& instance,
                                    std::span<const uint8_t>& program_bytes,
                                    uint32_t& pid) {
    pid = allocateProcessId();

    Expected<std::shared_ptr<Process>> process_exp =
        Process::create(program_bytes, instance, pid);
    if (!process_exp) {
        fmt::println("error: {}", process_exp.error().toString());
        freeProcessId(pid);
        return Errno::invalid;
    }

    processes_[pid] = std::move(*process_exp);

    return Errno::success;
}

Errno ProcessManager::runProcess(uint32_t pid, Instance& instance,
                                 uint32_t execve_stack) {
    if (pid >= processes_.size())
        return Errno::invalid;

    std::shared_ptr<Process>& proc = processes_[pid];
    if (!proc)
        return Errno::invalid;

    ContextManager& ctxt_manager = ContextManager::instance();
    Context& ctxt = ctxt_manager.createEmpty();

    ctxt.getEpilogues().push(nullptr);
    ctxt.setRunState(Context::RunState::running);

    proc->setExecveStack(execve_stack);
    proc->setActiveContext(ctxt);
    instance.as<Kernel>().switchToInstance(*proc);
    return Errno::success;
}

operations::Continuation ProcessManager::Runner_::action(Instance& instance) {
    assert(false && "Use of deprecated Function!");
    return nullptr;
}

operations::Continuation2
ProcessManager::Runner_::action2(Instance& instance,
                                 Value* stack_pointer) const {
    Kernel& kernel = manager_.kernel_;
    ProcessManager& proc_mgr = manager_;

    const uint32_t pid = static_cast<uint32_t>(stack_pointer[-2].i32);
    const uint32_t execve_stack = static_cast<uint32_t>(stack_pointer[-1].i32);

    /* Leave a result slot for the caller's call epilogue in case the kernel
     * is resumed at this point later. */
    Value* kernel_stack_pointer = stack_pointer - 2;
    kernel_stack_pointer[0] = static_cast<int32_t>(Errno::success);
    ++kernel_stack_pointer;

    if (!kernel.controller_->getInterruptsEnabled())
        fmt::println("warning: interrupts are still disabled after forking");

    std::shared_ptr<Process> proc;
    if (proc_mgr.getProcess(pid, proc) != Errno::success || !proc) {
        kernel_stack_pointer[-1] = static_cast<int32_t>(Errno::invalid);
        return {nullptr, kernel_stack_pointer};
    }

    kernel.getActiveContext().setStackPointer(kernel_stack_pointer);

    Errno result = proc_mgr.runProcess(pid, instance, execve_stack);
    if (result != Errno::success) {
        kernel_stack_pointer[-1] = static_cast<int32_t>(result);
        return {nullptr, kernel_stack_pointer};
    }

    return {proc->getEntry(), proc->getActiveContext().getStackPointer()};
}

Errno ProcessManager::cloneProcess(uint32_t pid, uint32_t& clone_pid) {
    // Invalid pid
    if (pid >= processes_.size())
        return Errno::invalid;

    std::shared_ptr<Process> original = processes_[pid];
    if (!original)
        return Errno::invalid;

    Context& original_ctx = original->getActiveContext();
    if (original_ctx.getRunState() != Context::RunState::in_syscall) {
        fmt::println("{}: impl error?", __PRETTY_FUNCTION__);
        __builtin_trap();
        return Errno::invalid;
    }

    clone_pid = allocateProcessId();
    Errno result = original->clone(clone_pid, processes_[clone_pid]);
    if (result != Errno::success)
        freeProcessId(clone_pid);

    return result;
}

operations::Continuation ProcessManager::Resumer_::action(Instance& instance) {
    assert(false && "Use of deprecated Function!");
    return nullptr;
}

operations::Continuation2
ProcessManager::Resumer_::action2(Instance& instance,
                                  Value* stack_pointer) const {
    Kernel& kernel = manager_.kernel_;

    const uint32_t pid = static_cast<uint32_t>(stack_pointer[-2].i32);
    const int32_t retval = stack_pointer[-1].i32;

    if (!kernel.controller_->getInterruptsEnabled())
        fmt::println("warning: interrupts are still disabled after forking");

    Errno result = Errno::success;
    std::shared_ptr<Process> proc;

    if (pid >= manager_.processes_.size() ||
        !(proc = manager_.processes_[pid])) {
        result = Errno::invalid;
    } else {
        Context& proc_ctx = proc->getActiveContext();
        if (proc_ctx.getRunState() != Context::RunState::in_syscall) {
            fmt::println("{}: impl error?", __PRETTY_FUNCTION__);
            __builtin_trap();
            result = Errno::invalid;
        } else {
            Value* proc_stack_pointer = proc_ctx.getStackPointer();
            proc_stack_pointer[0] = retval;
            Value* resumed_stack_pointer = proc_stack_pointer + 1;
            proc_ctx.setStackPointer(resumed_stack_pointer);
            proc_ctx.setRunState(Context::RunState::running);

            stack_pointer[0] = static_cast<int32_t>(Errno::success);
            kernel.getActiveContext().setStackPointer(stack_pointer + 1);
            kernel.switchToInstance(*proc);
            return {nullptr, resumed_stack_pointer};
        }
    }

    stack_pointer[0] = static_cast<int32_t>(result);
    return {nullptr, stack_pointer + 1};
}

Errno ProcessManager::getProcess(uint32_t pid,
                                 std::shared_ptr<Process>& proc_out) {
    if (pid >= processes_.size())
        return Errno::invalid;

    proc_out = processes_[pid];
    return Errno::success;
}

Errno ProcessManager::destroyProcess(uint32_t pid) {
    if (pid >= processes_.size())
        return Errno::invalid;

    if (!processes_[pid])
        return Errno::invalid;

    processes_[pid] = nullptr;
    return Errno::success;
}

Errno ProcessManager::readMemory(uint32_t pid, uint32_t kbuffer_offset,
                                 uint32_t pbuffer_offset, uint32_t count) {
    std::shared_lock lock(mutex_);

    if (pid >= processes_.size()) {
        fmt::println("Invalid PID: {}", pid);
        return Errno::invalid;
    }

    std::shared_ptr<Process>& process = processes_[pid];

    Memory& kernel_memory = kernel_.getGlobalState().getMemory();
    Memory& proc_memory = process->getGlobalState().getMemory();

    std::vector<uint8_t> tbuffer(count);
    MemoryManagementUnit& mmu = kernel_.getMMU();

    for (uint32_t i = 0; i < count; ++i) {
        uint32_t offset = pbuffer_offset + i;

        if (offset < VIRT_MEMORY) {
            if (!proc_memory.load(offset, tbuffer[i]))
                return Errno::BAD_ADDRESS;
        } else {
            if (!mmu.load(offset, tbuffer[i]))
                return Errno::BAD_ADDRESS;
        }
    }

    kernel_memory.store(kbuffer_offset, tbuffer);
    return Errno::success;
}

Errno ProcessManager::readMemoryCString(uint32_t pid, uint32_t kbuffer_offset,
                                        uint32_t pbuffer_offset,
                                        uint32_t maxlen) {
    std::shared_lock lock(mutex_);

    if (pid >= processes_.size())
        return Errno::invalid;

    std::shared_ptr<Process>& process = processes_[pid];

    Memory& kernel_memory = kernel_.getGlobalState().getMemory();
    Memory& proc_memory = process->getGlobalState().getMemory();
    MemoryManagementUnit& mmu = kernel_.getMMU();

    std::vector<uint8_t> tbuffer(maxlen);

    for (uint32_t i = 0; i <= maxlen; ++i) {
        if (i == maxlen)
            return Errno::NAME_TOO_LONG;

        uint32_t offset = pbuffer_offset + i;

        if (offset < VIRT_MEMORY) {
            if (!proc_memory.load(offset, tbuffer[i]))
                return Errno::BAD_ADDRESS;
        } else {
            if (!mmu.load(offset, tbuffer[i]))
                return Errno::BAD_ADDRESS;
        }

        if (tbuffer[i] == '\0')
            break;
    }

    for (uint32_t i = 0; i <= maxlen; ++i) {
        uint32_t offset = kbuffer_offset + i;

        if (offset < VIRT_MEMORY) {
            if (!kernel_memory.store(offset, tbuffer[i]))
                return Errno::BAD_ADDRESS;
        } else {
            if (!mmu.store(offset, tbuffer[i]))
                return Errno::BAD_ADDRESS;
        }

        if (tbuffer[i] == '\0')
            break;
    }

    return Errno::success;
}

Errno ProcessManager::writeMemory(uint32_t pid, uint32_t kbuffer_offset,
                                  uint32_t pbuffer_offset, uint32_t count) {
    std::shared_lock lock(mutex_);

    if (pid >= processes_.size()) {
        fmt::println("Invalid PID: {}", pid);
        return Errno::invalid;
    }

    std::shared_ptr<Process>& process = processes_[pid];

    Memory& kernel_memory = kernel_.getGlobalState().getMemory();
    Memory& proc_memory = process->getGlobalState().getMemory();
    MemoryManagementUnit& mmu = kernel_.getMMU();

    std::vector<uint8_t> buffer(count);

    for (uint32_t i = 0; i < count; ++i) {
        uint32_t offset = kbuffer_offset + i;

        if (offset < VIRT_MEMORY) {
            if (!kernel_memory.load(offset, buffer[i]))
                return Errno::BAD_ADDRESS;
        } else {
            if (!mmu.load(offset, buffer[i]))
                return Errno::BAD_ADDRESS;
        }
    }

    for (uint32_t i = 0; i < count; ++i) {
        uint32_t offset = pbuffer_offset + i;

        if (offset < VIRT_MEMORY) {
            if (!proc_memory.store(offset, buffer[i]))
                return Errno::BAD_ADDRESS;
        } else {
            if (!mmu.store(offset, buffer[i]))
                return Errno::BAD_ADDRESS;
        }
    }

    return Errno::success;
}

uint32_t ProcessManager::allocateProcessId() {
    std::unique_lock lock(mutex_);

    uint32_t pid;
    if (free_list_.empty()) {
        pid = static_cast<uint32_t>(processes_.size());
        processes_.push_back({});
    } else {
        pid = free_list_.top();
        free_list_.pop();
    }

    return pid;
}

void ProcessManager::freeProcessId(uint32_t pid) {
    std::unique_lock lock(mutex_);
    processes_[pid] = nullptr;
    free_list_.push(pid);
}

} // namespace runtime
